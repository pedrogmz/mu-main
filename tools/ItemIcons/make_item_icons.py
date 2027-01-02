#!/usr/bin/env python3
"""Makes the item pictures of OpenMU's admin panel from the client's own item drawing.

Needs a web build with MU_ITEM_SHEET (docs/item-icons.md), served at --url, and a Chromium browser with WebGPU.
Run: uv run --with pillow --with numpy --with websocket-client tools/ItemIcons/make_item_icons.py --url ... --out ... 0:101 7:91-95

Every sheet is photographed on black and on white: a pixel's alpha is how little of the background shows through it.
"""

import argparse
import base64
import io
import json
import pathlib
import subprocess
import tempfile
import time
import urllib.request

import numpy
import websocket
from PIL import Image

ITEMS = pathlib.Path(__file__).resolve().parents[2] / "src" / "bin" / "Data" / "Items"

# The pictures of the panel: a box of CELL pixels per inventory cell, with a margin around it for what stands out of
# the box (MuItem.razor.css moves the picture back by it).
CELL = 42
MARGIN_WIDTH = 38
MARGIN_HEIGHT = 42
# Between the pictures of a sheet, so that a wide glow doesn't reach the next one.
GAP = 42

# The client draws an item as large as the window is high. At this height a cell is as large as in the picture.
WINDOW_WIDTH = 1920
WINDOW_HEIGHT = 1008

# The levels which look different (ItemViewModel.LevelMapping of the panel).
LEVELS = (0, 3, 5, 7, 9, 11, 13, 15)
# Groups below it have excellent pictures and one per level.
FIRST_GROUP_WITHOUT_LEVELS = 12
EXCELLENT_FLAGS = 1
# The moment of the moving glows, in milliseconds.
SHEET_TIME = 2000
LOAD_TIMEOUT = 90
# The page's own elements (loading screen, buttons) cover the canvas of the game.
HIDE_PAGE = """(() => {
    const style = document.createElement('style');
    style.textContent = 'body *:not(canvas):not(:has(canvas)) { display: none !important }';
    document.head.append(style);
    return 1;
})()"""
# An exported function throws until the module runs.
READY = "(() => { try { return Module._MuWeb_ItemSheetReady() === 1 } catch { return false } })()"


class Browser:
    def __init__(self, path, url):
        self.profile = tempfile.TemporaryDirectory(ignore_cleanup_errors=True)
        self.process = subprocess.Popen([
            path, "--headless=new", "--remote-debugging-port=0", "--remote-allow-origins=*", "--enable-unsafe-webgpu",
            "--use-gl=angle", "--use-angle=d3d11", "--no-first-run", "--guest", "--mute-audio",
            f"--user-data-dir={self.profile.name}", f"--window-size={WINDOW_WIDTH},{WINDOW_HEIGHT}", "about:blank"])
        port_file = pathlib.Path(self.profile.name) / "DevToolsActivePort"
        wait_for(lambda: port_file.exists() and port_file.read_text().strip(), 30, "the browser")
        port = port_file.read_text().split()[0]
        pages = json.load(urllib.request.urlopen(f"http://127.0.0.1:{port}/json/list"))
        page = next(page for page in pages if page["type"] == "page" and page["url"] == "about:blank")
        self.socket = websocket.create_connection(page["webSocketDebuggerUrl"], max_size=None, timeout=60)
        self.last_id = 0
        self.call("Emulation.setDeviceMetricsOverride", width=WINDOW_WIDTH, height=WINDOW_HEIGHT, deviceScaleFactor=1,
                  mobile=False)
        self.call("Page.navigate", url=url)

    def call(self, method, **params):
        self.last_id += 1
        self.socket.send(json.dumps({"id": self.last_id, "method": method, "params": params}))
        while True:
            answer = json.loads(self.socket.recv())
            if answer.get("id") == self.last_id:
                if "error" in answer:
                    raise RuntimeError(f"{method}: {answer['error']}")
                return answer["result"]

    def run(self, script):
        result = self.call("Runtime.evaluate", expression=script, awaitPromise=True, returnByValue=True)
        if "exceptionDetails" in result:
            raise RuntimeError(result["exceptionDetails"])
        return result["result"].get("value")

    def photograph(self):
        # Two frames of the game, so that the one on screen has the last change.
        self.run("new Promise(done => setTimeout(() => requestAnimationFrame(() => requestAnimationFrame(done)), 250))"
                 ".then(() => 1)")
        data = self.call("Page.captureScreenshot", format="png")["data"]
        return numpy.asarray(Image.open(io.BytesIO(base64.b64decode(data))).convert("RGB")).astype(float)

    def close(self):
        try:
            self.call("Browser.close")
            self.process.wait(20)
        except Exception:
            self.process.kill()
        self.profile.cleanup()


def wait_for(condition, seconds, what):
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        if condition():
            return
        time.sleep(0.5)
    raise TimeoutError(f"No answer of {what} in {seconds} s")


def read_items():
    items = {}
    for path in ITEMS.glob("Group*.json"):
        group = json.loads(path.read_text(encoding="utf-8-sig"))
        for item in group["items"]:
            if "name" in item:
                items[group["group"], item["number"]] = item
    return items


def parse_selection(texts, items):
    for text in texts:
        group, numbers = text.split(":")
        first, _, last = numbers.partition("-")
        for number in range(int(first), int(last or first) + 1):
            if (int(group), number) in items:
                yield int(group), number


def looks_of(group):
    if group >= FIRST_GROUP_WITHOUT_LEVELS:
        return [(0, 0, "")]
    return [(level, flags, suffix) for level in LEVELS for flags, suffix in ((0, ""), (EXCELLENT_FLAGS, "_e"))]


def pictures_of(selection, items):
    for group, number in selection:
        item = items[group, number]
        columns, rows = item.get("width", 1), item.get("height", 1)
        for level, flags, suffix in looks_of(group):
            yield {"name": f"item_{group}_{number}_{level}{suffix}.png", "item": (group, number, level, flags, 0),
                   "columns": columns, "rows": rows, "width": columns * CELL + 2 * MARGIN_WIDTH,
                   "height": rows * CELL + 2 * MARGIN_HEIGHT}


def sheets_of(pictures):
    """Places the pictures in rows, as many on a sheet as fit."""
    sheet, x, y, row_height = [], 0, 0, 0
    for picture in pictures:
        if x + picture["width"] > WINDOW_WIDTH:
            x, y, row_height = 0, y + row_height, 0
        if y + picture["height"] > WINDOW_HEIGHT:
            yield sheet
            sheet, x, y, row_height = [], 0, 0, 0
        sheet.append({**picture, "x": x, "y": y})
        x += picture["width"] + GAP
        row_height = max(row_height, picture["height"] + GAP)
    if sheet:
        yield sheet


def without_background(on_black, on_white):
    alpha = 255 - (on_white - on_black).mean(axis=2)
    # What only adds light (a glow) hides nothing of the background: it is as opaque as it is bright.
    alpha = numpy.clip(numpy.maximum(alpha, on_black.max(axis=2)), 0, 255)
    color = numpy.where(alpha[..., None] > 0, on_black * 255 / numpy.maximum(alpha, 1)[..., None], 0)
    return numpy.dstack([numpy.clip(color, 0, 255), alpha]).round().astype(numpy.uint8)


def photograph_sheet(browser, sheet):
    calls = [f"Module._MuWeb_ItemSheetBegin(0, {SHEET_TIME})"]
    for picture in sheet:
        box = (picture["x"] + MARGIN_WIDTH, picture["y"] + MARGIN_HEIGHT, picture["columns"] * CELL,
               picture["rows"] * CELL)
        calls.append(f"Module._MuWeb_ItemSheetAdd({','.join(map(str, picture['item'] + box))})")
    browser.run(";".join(calls) + ";1")
    on_black = browser.photograph()
    browser.run("Module._MuWeb_ItemSheetBackground(1);1")
    return without_background(on_black, browser.photograph())


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("items", nargs="+", help="group:number or group:first-last")
    parser.add_argument("--url", required=True)
    parser.add_argument("--out", required=True, type=pathlib.Path)
    parser.add_argument("--browser", default=r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe")
    arguments = parser.parse_args()

    items = read_items()
    sheets = list(sheets_of(pictures_of(parse_selection(arguments.items, items), items)))
    arguments.out.mkdir(parents=True, exist_ok=True)
    browser = Browser(arguments.browser, arguments.url)
    try:
        wait_for(lambda: browser.run(READY), LOAD_TIMEOUT, "the game")
        browser.run(HIDE_PAGE)
        # The game draws its cursor: in the last corner, all but a pixel of it is outside.
        browser.call("Input.dispatchMouseEvent", type="mouseMoved", x=WINDOW_WIDTH - 1, y=WINDOW_HEIGHT - 1)
        for index, sheet in enumerate(sheets):
            pixels = photograph_sheet(browser, sheet)
            for picture in sheet:
                x, y = picture["x"], picture["y"]
                part = pixels[y:y + picture["height"], x:x + picture["width"]]
                if not part[..., 3].any():
                    print(f"empty: {picture['name']}")
                    continue
                Image.fromarray(part, "RGBA").save(arguments.out / picture["name"], optimize=True)
            print(f"sheet {index + 1} of {len(sheets)}", flush=True)
    finally:
        browser.close()


if __name__ == "__main__":
    main()
