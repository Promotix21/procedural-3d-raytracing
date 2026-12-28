#!/usr/bin/env python3
"""Finds missing or cut-off frames before you make a video. Usage: check_frames.py FOLDER [FRAME_COUNT]"""
import pathlib
import re
import sys

if len(sys.argv) < 2:
    sys.exit(__doc__)
found = {int(re.search(r"\d+", p.stem)[0]): p for p in pathlib.Path(sys.argv[1]).glob("f*.png")}
count = int(sys.argv[2]) if len(sys.argv) > 2 else max(found, default=-1) + 1
missing = [i for i in range(count) if i not in found]
broken = [i for i, p in sorted(found.items()) if not p.read_bytes().endswith(b"IEND\xaeB`\x82")]
print(f"{len(found)} frames found, {len(missing)} missing, {len(broken)} broken")
if missing or broken or not count:
    sys.exit(f"missing: {missing[:20]}  broken: {broken[:20]}")
