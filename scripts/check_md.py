#!/usr/bin/env python3
"""Checks every <topic>_example.md against the source files of its folder.

Rules:
  * the md file has the required sections, "Reference" is the last one
  * the screenshot file exists and is linked
  * every code block under a heading like  ### `main.cpp`  is identical to
    that file (looked up in the example folder first, then in the repo root)
  * every source file of the folder (*.cpp, *.hpp, CMakeLists.txt) is shown
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SECTIONS = ["Goal", "Screenshot", "Build and run", "Code", "Explanation", "Reference"]
errors = []


def fail(folder, message):
    errors.append(f"{folder}: {message}")


def check(folder: pathlib.Path):
    name = folder.name.split("_", 1)[1]
    md_path = folder / f"{name}_example.md"
    if not md_path.exists():
        fail(folder.name, f"missing {md_path.name}")
        return
    text = md_path.read_text()

    headings = re.findall(r"^## (.+)$", text, flags=re.M)
    if headings != SECTIONS:
        fail(folder.name, f"sections are {headings}, expected {SECTIONS}")

    if not (folder / "screenshot.png").exists():
        fail(folder.name, "missing screenshot.png")
    if "screenshot.png" not in text:
        fail(folder.name, "screenshot.png is not linked in the md file")

    pattern = re.compile(r"^### `([^`]+)`\n\n```[a-z+]*\n(.*?)\n```", re.M | re.S)
    shown = set()
    for rel, body in pattern.findall(text):
        path = folder / rel
        if not path.exists():
            path = ROOT / rel
        if not path.exists():
            fail(folder.name, f"{rel}: file not found")
            continue
        if body.strip() != path.read_text().strip():
            fail(folder.name, f"{rel}: code in md differs from the source file")
        shown.add(path.resolve())

    for pattern_glob in ("*.cpp", "*.hpp", "CMakeLists.txt"):
        for source in folder.glob(pattern_glob):
            if source.resolve() not in shown:
                fail(folder.name, f"{source.name} is not shown in the md file")


folders = sorted(p for p in ROOT.iterdir() if p.is_dir() and re.match(r"\d\d_", p.name))
for folder in folders:
    check(folder)

if errors:
    print("md check failed:")
    for e in errors:
        print("  " + e)
    sys.exit(1)
print(f"md check passed for {len(folders)} folders")
