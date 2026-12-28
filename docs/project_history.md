# From first test to film

*The Connected Agency* is a 110-second film. Every frame was drawn by C++ code. This is how the work went, checked against the project's files.

| Stage | What happened |
|---|---|
| Research | Looking at open-source work that builds 3D worlds with code, above all cpp-3d-styles |
| First tests | Google Gemini models built small scenes. The camera moves were the useful result. |
| White boxes | A 45-second film of plain shapes, 640 x 360, 1,080 frames. The laptop drew all of it in 46 seconds. It looked simple, but it proved the camera. |
| The map | A concept map with separate districts, each with its own outline and one moving machine. ChatGPT helped with the pictures. |
| Building | Claude wrote most of the C++ code: ground, rivers, forest, railway, houses, monuments. One district at a time. |
| First renderer | The early versions used rasterization with shadows and reflections, on the processor |
| Final renderer | The last version uses path tracing on the processor, with Intel Embree and Open Image Denoise |
| Many previews | Small and grainy on purpose. Most problems showed up only when the whole film played. |
| Final frames | 1,978 frames on Modal and 662 on Claude Duet, all on processors |
| Last steps | Joining the frames, sound, and a check from start to end |

**What people did:** the idea, the order, the taste, and the decision when something was good enough.
**What AI did:** most of the typing, many calculations, and a lot of patient repetition.
