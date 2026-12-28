#!/usr/bin/env bash
# Full-quality frames, then a video. Stop it at any time: finished frames are kept and skipped next time.
# Usage: scripts/film.sh [CONFIG] [SIZE] [SAMPLES]
set -euo pipefail
cd "$(dirname "$0")/.."
config=${1:-configs/island_town.cfg}; size=${2:-1920x1080}; spp=${3:-64}
name=$(basename "$config" .cfg); frames=frames/${name}_${size}_$spp
./build/p3rt frames "$config" "$frames" --size "$size" --spp "$spp" --denoise --fps 24
python3 scripts/check_frames.py "$frames"
mkdir -p out
ffmpeg -v error -y -framerate 24 -i "$frames/f%05d.png" -c:v libx264 -preset slow -crf 16 -pix_fmt yuv420p -movflags +faststart "out/$name.mp4"
echo "out/$name.mp4"
