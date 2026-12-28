#!/usr/bin/env bash
# A small, fast film of the whole camera path. Usage: scripts/preview.sh [CONFIG] [MODE] [SIZE]
set -euo pipefail
cd "$(dirname "$0")/.."
config=${1:-configs/island_town.cfg}; mode=${2:-ray}; size=${3:-640x360}
[ -x build/p3rt ] || { cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --parallel; }
mkdir -p out
name=out/$(basename "$config" .cfg)_$mode.mp4
./build/p3rt stream "$config" --mode "$mode" --size "$size" --spp 4 --fps 24 |
  ffmpeg -v error -y -f image2pipe -c:v ppm -framerate 24 -i - -c:v libx264 -crf 18 -pix_fmt yuv420p "$name"
echo "$name"
