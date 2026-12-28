# Procedural world generation

The world is made by rules, so you can change a number and draw it again.

## Ask for a first scene

```text
Write one C++20 file, main.cpp, that draws a small white tower on a round board, with eight simple houses around it.
Rules:
- no external libraries
- usage: ./shot FRAME WIDTH, and print one binary PPM image (16:9) to standard output
- 96 frames; the tower rises in three stages and the camera moves slowly around it
- use all processor cores
- keep every camera number together, in one place, with a comment
Plain shapes and simple light only. I want to judge the camera first.
Tell me the exact commands to compile it and to render frame 36.
```

## Add one area to the world

```text
Read src/world.cpp and configs/island_town.cfg first.
Add one new area: [for example, a harbour with three piers and a crane].
Work from large to small: ground shape, one landmark, streets, houses, small details.
Rules:
- use the existing shapes in src/mesh.hpp and add a new one only if needed
- every size that I may want to change becomes a setting in the .cfg file, with a safe default
- use hash01() with the seed for variation, so the same seed always gives the same world
- do not change other areas or the camera
Then build, run the tests, and draw one clay picture and one ray picture from the film camera.
```
