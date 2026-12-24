#!/usr/bin/env python3
"""Each target compiles one GPU device adapter, and the browser's says its frames may not wait on the GPU.

A wait inside a browser frame gives the page the thread, the browser destroys the canvas texture and WebGPU rejects the
frame's whole command buffer. The other targets' frames wait: it paces them to the display.

Usage: check_gpu_frame_waits.py <repo root>
"""
import re
import sys
from pathlib import Path

TARGETS_WITHOUT_WAITS = {"web"}
ADAPTER = re.compile(r"^[^#\n]*\"(Render/Renderer/Adapters/GpuDevice\w+\.cpp)\"", re.MULTILINE)
FRAMES_MAY_WAIT = re.compile(r"\bbool\s+TargetFramesMayWait\(\)\s*\{\s*return\s+(true|false)\s*;\s*\}")


def problems(root):
    found = []
    targets = sorted((root / "cmake" / "targets").glob("*.cmake"))
    missing = TARGETS_WITHOUT_WAITS - {target.stem for target in targets}
    found += [f"cmake/targets/{name}.cmake: missing" for name in sorted(missing)]
    for target in targets:
        path = target.relative_to(root).as_posix()
        adapters = ADAPTER.findall(target.read_text(encoding="utf-8"))
        if len(adapters) != 1:
            found.append(f"{path}: expected one GpuDevice adapter, found {len(adapters)}")
            continue
        answer = FRAMES_MAY_WAIT.search((root / "src" / "source" / adapters[0]).read_text(encoding="utf-8"))
        expected = "false" if target.stem in TARGETS_WITHOUT_WAITS else "true"
        if answer is None or answer.group(1) != expected:
            found.append(f"{path}: {adapters[0]}: TargetFramesMayWait() must return {expected}")
    return found


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    found = problems(Path(argv[1]).resolve())
    for problem in found:
        print(problem)
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
