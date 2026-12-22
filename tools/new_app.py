#!/usr/bin/env python3
"""Create apps/<name>/ from apps/_template."""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def new_app(name, root=ROOT):
    if not re.fullmatch(r"[a-z][a-z0-9_]{0,40}", name or ""):
        raise ValueError("name must be lower case letters, digits and _, starting with a letter")
    dst = root / "apps" / name
    if dst.exists():
        raise FileExistsError(f"{dst} already exists")
    dst.mkdir(parents=True)
    for f in (root / "apps" / "_template").iterdir():
        (dst / f.name).write_text(f.read_text().replace("__NAME__", name))
    return dst


if __name__ == "__main__":
    try:
        print(f"created {new_app(sys.argv[1] if len(sys.argv) > 1 else '')}")
    except (ValueError, FileExistsError) as e:
        sys.exit(f"ERROR: {e}")
