# Procedural 3D Ray Tracing
### From Code to Cinema

[![build](https://github.com/Promotix21/procedural-3d-raytracing/actions/workflows/build.yml/badge.svg)](https://github.com/Promotix21/procedural-3d-raytracing/actions/workflows/build.yml)

![A town around a clock tower at night, drawn by the code in this repository](assets/night.jpg)

A small path tracer and a whole procedural world in readable C++20. No game engine, no libraries, no graphics card. About 1,000 lines, made for learning.

**[Part 1: the film](https://www.youtube.com/watch?v=JIq65SNHIYg)** · [Part 2: how it was made](https://www.youtube.com/watch?v=pUoNEjFbcvY) · [Interactive guide](https://www.webxexpert.com/labs/procedural-3d-raytracing)

## The film behind it

[![A frame of The Connected Agency](assets/film_hero.jpg)](https://www.youtube.com/watch?v=JIq65SNHIYg)

*The Connected Agency* is a 110-second film made with C++ code and AI coding assistants on a laptop with a GTX 1650, plus some cloud time. This repository is **not** the film's source code. It is a clean teaching version, written for this release, that shows the same ideas in a size you can read in an evening. The film's world, artwork and textures are not included.

## Quick start

```bash
git clone https://github.com/Promotix21/procedural-3d-raytracing.git
cd procedural-3d-raytracing
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/p3rt still configs/tiny_study.cfg first.png --denoise
```

Open `first.png`. It should take a few seconds.

**You need** a C++20 compiler and CMake 3.16. FFmpeg and Python 3 are needed only for videos and helper scripts.

| System | Install |
|---|---|
| Ubuntu, Debian, Pop!_OS, WSL | `sudo apt install build-essential cmake git ffmpeg python3` |
| macOS | `xcode-select --install` and `brew install cmake ffmpeg` |
| Windows | Visual Studio 2022 with C++ (the program is then in `build\Release`), or WSL. The `.sh` scripts need WSL. |

## One world, three ways to draw it

![The same view drawn with rasterization, ray tracing and path tracing](assets/three_ways.jpg)

| Mode | What it does | What to look for |
|---|---|---|
| `raster` | Puts triangles on pixels. No rays. | No shadows |
| `ray` | Follows one ray to the surface, one to the sun, and mirrors | Sharp shadows, reflections |
| `path` | Follows light as it bounces around | Soft shadows, warm light between the houses |
| `clay`, `wire`, `depth` | For checking shapes and camera | |

[What is the difference?](docs/concepts.md) Also explains CPU and GPU, RTX, RAM and VRAM.

## More to try

```bash
# the night picture at the top
./build/p3rt still configs/night_lights.cfg night.png --time 8.2 --size 1920x1080 --spp 144 --denoise

# a quick film of the camera path (needs FFmpeg)
scripts/preview.sh configs/island_town.cfg clay

# change one thing
./build/p3rt still configs/island_town.cfg tall.png --time 7.6 --set tower_height=26 --set seed=12

# the full film, 288 frames; you can stop and continue
scripts/film.sh
```

`./build/p3rt --help` lists every option.

![Grain disappears as the number of samples grows from 1 to 64](assets/samples.jpg)

## What is inside

| | |
|---|---|
| [`src/`](src) | World, camera, search tree and renderers. [Architecture](docs/architecture.md) |
| [`configs/`](configs) | Three worlds: evening town, night town, small study |
| [`examples/first_scene/`](examples/first_scene) | One file, the shortest way to a first picture |
| [`prompts/`](prompts) | 16 prompts for AI assistants, from first idea to final check |
| [`docs/`](docs) | [Concepts](docs/concepts.md), [camera paths](docs/camera_paths.md), [local and cloud](docs/local_and_cloud.md), [troubleshooting](docs/troubleshooting.md), [project history](docs/project_history.md) |
| [`scripts/`](scripts) | Preview, full film, time and cost estimate, frame check |
| [`tests/`](tests) | `ctest --test-dir build` |

**Features:** procedural terrain, town, forest, water, turning gears and a train · camera curves with a collision check · sun with soft shadows, sky, glowing windows, metal, water · grain filter · same picture on any number of threads.

## Hardware
Any 64-bit computer from the last ten years should do. 4 GB of memory is enough. More cores mean less waiting. Measured on a Ryzen 5 5600H laptop that was busy with other work:

| Picture | Time |
|---|---|
| `tiny_study`, 640 x 360, path, 32 samples, filter | 3.2 s |
| `island_town`, 1920 x 1080, raster | 0.3 s |
| `island_town`, 1920 x 1080, ray, 16 samples | 6.3 s |
| `island_town`, 1920 x 1080, path, 16 samples, filter | 19 s |

## Known limitations
- It runs on the processor only. There is no GPU version and no hardware-accelerated ray tracing.
- It has no textures, no smooth shading, no glass that you can look through, no motion blur and no fog in valleys.
- The grain filter works on single frames, so films with few samples can flicker.
- Very bright reflections on rough metal are simplified to avoid white dots.
- It is made for learning. For production, look at Blender, Embree or a game engine.

## Licence and credits
The code, configurations, prompts and documents are under the [MIT licence](LICENSE), copyright 2026 WebX Expert, Rajesh Kumar. Frames from the film are **not** included in that licence. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for these pictures, the published methods used here and the tools behind the film.

The project started from ideas in [cpp-3d-styles](https://github.com/petergpt/cpp-3d-styles) by petergpt. AI assistants, mainly Claude, helped to write the code. If you build something with it, open an issue and show it.
