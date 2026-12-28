# First scene
One C++ file and no search tree: a tower rises on a round board. It uses a different method from the main program. Each ray walks forward in steps, guided by a formula for the distance to the nearest shape ("ray marching"). It is the shortest way to a first picture.

```bash
g++ -std=c++20 -O3 -pthread main.cpp -o shot
./shot 36 640 > frame36.ppm
ffmpeg -y -i frame36.ppm frame36.png
```

There are 96 frames, numbered 0 to 95.
