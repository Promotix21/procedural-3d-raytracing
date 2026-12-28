# Architecture

```mermaid
flowchart LR
  A[configs/*.cfg] --> B[World<br/>shapes, materials, sky]
  A --> C[CameraPath<br/>smooth curve]
  B -->|triangles at time t| D[Bvh<br/>search tree]
  C -->|camera at time t| E[render]
  D --> E
  E --> F[toneMap] --> G[PNG or FFmpeg]
```

| File | Job |
|---|---|
| `src/vec.hpp` | Vectors, random numbers, noise |
| `src/mesh.*` | Shapes: box, cylinder, dome, ring, gear, roof, tree |
| `src/bvh.*` | Search tree, "what is hit first?" and "is anything in the way?" |
| `src/world.*` | Reads the settings and builds the island, town, tower, railway and forest |
| `src/camera.*` | Curve through the camera keys, distance to the nearest surface |
| `src/render.*` | The three renderers, the grain filter, the colour curve and the PNG writer |
| `src/main.cpp` | The `p3rt` command |

## Three rules
1. **Everything depends on the time of the frame.** There is no clock and no random number without a seed. Frame 100 is the same whether you draw it first, last or alone. That is what lets you share the frames between computers.
2. **The number of threads never changes the picture.** The random numbers of a pixel depend on its position, not on the thread that draws it. A test checks this.
3. **The world does not know the renderer.** It only delivers triangles and materials, so you can replace either side.

## Follow one frame
1. `World::at(t)` copies the still parts and puts gears, rings and train where they are at that moment.
2. `Bvh::build` sorts the triangles into the tree. This takes about 0.2 seconds for the sample world.
3. `CameraPath::camera(t)` gives the position, direction and lens.
4. `render` follows the rays. Look at `Scene::whitted` for ray tracing and `Scene::path` for path tracing. They are short enough to compare side by side.
5. `toneMap` turns light into screen colours, and `writePng` saves the file.

## What the film's renderer does differently
The film uses the same idea, path tracing on the processor, with stronger tools: Intel Embree for the tree, Open Image Denoise for the grain, photographed materials, motion blur, and a filter that looks at neighbouring frames. That code is mixed with artwork and is not part of this repository.
