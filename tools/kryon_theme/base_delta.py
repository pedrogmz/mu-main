#!/usr/bin/env python3
"""What changed in the base theme (modern) since the snapshot the Kryon theme is pinned to.

Usage, from the MuMain root:
    python tools/kryon_theme/base_delta.py              # pinned snapshot -> base theme folder now
    python tools/kryon_theme/base_delta.py --to HEAD    # pinned snapshot -> a commit's base theme

Run it before moving the pin (generate_theme.py --pin). It lists:
  - documents (.rml) and art added, removed or changed: a changed document can move or regroup the
    elements Kryon's handmade stylesheets place; a document Kryon forks in handmade/ needs the
    change ported by hand;
  - for each changed stylesheet, every property that changed (selector, property, old -> new),
    marked KRYON when handmade/<same name> sets that property on that selector itself (Kryon's
    value wins, but it was written against the old one), or NEW when Kryon does not (the theme
    takes upstream's value as soon as the pin moves). Kryon's handmade lengths assume the base
    geometry, so NEW lengths and font sizes are the ones to check against a screenshot.
Only the Python standard library and git are needed.
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
THEMES_DIR = "src/bin/Data/Interface/RmlUi/themes"


def git(*args):
    result = subprocess.run(["git", *args], capture_output=True)
    if result.returncode != 0:
        sys.exit("git %s failed: %s" % (" ".join(args), result.stderr.decode(errors="replace").strip()))
    return result.stdout


def pinned_tree():
    for line in (HERE / "base.lock").read_text(encoding="utf-8").splitlines():
        if line.strip().startswith("tree="):
            return line.split("=", 1)[1].strip()
    sys.exit("no tree= in base.lock")


def files_at(treeish):
    """{relative path: blob id} of a tree (the pinned snapshot, or <rev>:<base folder>)."""
    out = git("ls-tree", "-r", treeish).decode()
    return {line.split("\t", 1)[1]: line.split()[2] for line in out.splitlines()}


def files_on_disk(folder):
    """{relative path: blob id} of the base theme's folder as it is, uncommitted changes included."""
    paths = sorted(p for p in folder.rglob("*") if p.is_file())
    ids = git("hash-object", "--", *map(str, paths)).decode().split() if paths else []
    return {p.relative_to(folder).as_posix(): i for p, i in zip(paths, ids)}


def blob_text(blob):
    return git("cat-file", "blob", blob).decode("utf-8", errors="replace")


def declarations(text):
    """{(selector, property): value} of a stylesheet; @spritesheet blocks included by name."""
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    out = {}
    for selectors, body in re.findall(r"([^{}]+)\{([^{}]*)\}", text):
        for selector in (" ".join(s.split()) for s in selectors.split(",")):
            if not selector:
                continue
            for decl in body.split(";"):
                if ":" in decl:
                    key, value = decl.split(":", 1)
                    out[(selector, key.strip())] = " ".join(value.split())
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--to", help="a commit whose base theme to compare with (default: the folder on disk)")
    args = ap.parse_args()

    data = json.loads((HERE / "tokens.json").read_text(encoding="utf-8"))
    base = "%s/%s" % (THEMES_DIR, data["baseTheme"])
    handmade = HERE / "handmade"
    old = files_at(pinned_tree())
    new = files_at("%s:%s" % (args.to, base)) if args.to else files_on_disk(Path(base))

    added = sorted(set(new) - set(old))
    removed = sorted(set(old) - set(new))
    changed = sorted(p for p in set(old) & set(new) if old[p] != new[p])
    if not (added or removed or changed):
        print("The %s theme matches the pinned snapshot: nothing to do." % data["baseTheme"])
        return

    print("%s theme since the pin: %d added, %d removed, %d changed\n" % (
        data["baseTheme"], len(added), len(removed), len(changed)))
    for path in added:
        print("  added    %s" % path)
    for path in removed:
        print("  removed  %s%s" % (path, "   (Kryon still has handmade/%s)" % path if (handmade / path).exists() else ""))
    for path in changed:
        if path.endswith(".rcss"):
            continue
        note = ""
        if path.endswith(".rml"):
            note = "   FORKED in handmade/: port the change" if (handmade / path).exists() else \
                   "   check Kryon's styles for this window"
        print("  changed  %s%s" % (path, note))

    for path in (p for p in changed if p.endswith(".rcss")):
        before, after = declarations(blob_text(old[path])), declarations(blob_text(new[path]))
        own_file = handmade / Path(path).name
        own = declarations(own_file.read_text(encoding="utf-8")) if own_file.exists() else {}
        rows = [(key, before.get(key), after.get(key)) for key in sorted(set(before) | set(after))
                if before.get(key) != after.get(key)]
        if not rows:
            continue
        print("\n%s (%d properties)" % (path, len(rows)))
        for (selector, prop), was, now in rows:
            mark = "KRYON" if (selector, prop) in own else "NEW  "
            print("  %s %-44s %-18s %s -> %s" % (mark, selector[:44], prop, was, now))


if __name__ == "__main__":
    main()
