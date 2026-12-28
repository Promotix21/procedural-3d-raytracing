#!/usr/bin/env python3
"""How long will the film take, and what would it cost elsewhere?

Times three real frames on this computer. Example:
  scripts/estimate.py configs/island_town.cfg --size 1920x1080 --spp 64 --frames 288 --price 0.05
--price is the price of one processor core for one hour. Look it up: prices change.
"""
import argparse
import os
import pathlib
import subprocess
import tempfile
import time

a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
a.add_argument("config")
a.add_argument("--size", default="1920x1080")
a.add_argument("--spp", default="64")
a.add_argument("--frames", type=int, default=288)
a.add_argument("--fps", type=float, default=24)
a.add_argument("--price", type=float)
o = a.parse_args()
tool = pathlib.Path(__file__).resolve().parent.parent / "build" / "p3rt"
times = []
with tempfile.TemporaryDirectory() as folder:
    for part in (0.1, 0.5, 0.9):
        start = time.time()
        subprocess.run([tool, "still", o.config, f"{folder}/x.png", "--size", o.size, "--spp", o.spp, "--denoise",
                        "--time", str(part * o.frames / o.fps)], check=True, stderr=subprocess.DEVNULL)
        times.append(time.time() - start)
frame, cores = sum(times) / 3, os.cpu_count()
print(f"one frame: {frame:.1f} s on {cores} threads (measured {', '.join(f'{t:.1f}' for t in times)})")
print(f"{o.frames} frames: {frame * o.frames / 3600:.2f} hours on this computer, {frame * o.frames * cores / 3600:.1f} thread-hours")
if o.price:
    print(f"at {o.price} per core-hour: about {frame * o.frames * cores / 3600 * o.price:.2f}, plus memory and storage. A cloud core may be faster or slower.")
