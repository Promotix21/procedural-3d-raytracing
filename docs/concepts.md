# How pictures are made: the ideas in plain words

## Three ways to draw a triangle

| | Rasterization | Ray tracing | Path tracing |
|---|---|---|---|
| The question | Which pixels does this triangle cover? | What does this pixel see? | How much light reaches this pixel, from everywhere? |
| Loop | for every triangle, for every pixel | for every pixel, follow a ray | for every pixel, follow many random paths |
| Shadows | need an extra trick | one more ray towards the light | appear by themselves, with soft edges |
| Mirrors | need an extra trick | the ray bounces off | appear by themselves |
| Light that bounces from wall to wall | guessed | guessed | calculated |
| Weak point | light is faked | bounced light is missing | grain, and time |
| In this project | `--mode raster` | `--mode ray` | `--mode path` |

"Ray tracing" is also used as a name for the whole family. Path tracing is one member of it.

Try all three on the same view:

```bash
for m in raster ray path; do ./build/p3rt still configs/island_town.cfg $m.png --mode $m --time 7.6; done
```

## Where grain comes from
A path tracer guesses. Each ray takes a random turn, and the pixel is the average of all guesses. Four times as many samples halve the grain, so the last bit of quality is the expensive bit. `--denoise` averages neighbouring pixels that belong to the same surface. It saves a lot of time and loses a little fine detail.

## The search tree
The sample world has about 210,000 triangles. Testing every ray against every triangle would take minutes for a small picture. `src/bvh.cpp` puts the triangles in boxes inside boxes. A ray that misses a box skips everything in it. This one idea makes ray tracing practical, on every kind of hardware.

## Processor and graphics card
- A **processor (CPU)** has a few strong cores. Each one is good at work that changes direction all the time.
- A **graphics card (GPU)** has hundreds or thousands of small cores. They are fast when many of them do the same thing at once. Rays that bounce in all directions are harder for them than a flat surface, but there are a great many cores.
- **Software ray tracing** means that ordinary instructions do the tree search. It can run on a CPU or on a GPU.
- **Hardware-accelerated ray tracing** means that the chip has special circuits for the box and triangle tests. NVIDIA calls these cards RTX. AMD and Intel have them too.

These are two separate questions: *which chip does the work*, and *does it have special circuits for it*. The method and the picture can be the same in all cases. The time is different.

**You do not need an RTX card to learn ray tracing.** This project uses only the processor. So did the final frames of The Connected Agency.

## Memory
- **System memory (RAM)** belongs to the processor. A laptop often has 8 to 32 GB, and you can sometimes add more.
- **Video memory (VRAM)** belongs to the graphics card. It is fast and small, and you cannot add to it. A GTX 1650 has 4 GB.

A GPU renderer works best when the world, the textures and the search tree all fit in VRAM. If they do not fit, it has to move data back and forth, or it stops. A CPU renderer can use the larger system memory. The film's renderer needed about 5.8 GB for a 1920 x 1080 frame. That did not fit into 4 GB of VRAM, but it did fit into system memory.
