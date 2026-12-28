# Troubleshooting

| Problem | Reason and fix |
|---|---|
| `CMake 3.16 or higher is required` | Install a newer CMake, or compile without it: `g++ -std=c++20 -O3 -pthread src/*.cpp -o p3rt` |
| Errors about C++20 | You need GCC 11, Clang 14 or Visual Studio 2022, or newer |
| It is very slow | Check that the build type is Release. A debug build is many times slower. |
| The picture is full of grain | Use more samples (`--spp 64`) or `--denoise` |
| Small details look smeared | The filter has too little to work with. Use more samples and keep `--denoise`. |
| The picture is black | The camera may be inside an object. Try `--mode clay` and look at the last column of `p3rt path`. |
| `warning: '...' is not a known setting` | There is a typing mistake in the `.cfg` file |
| The computer stops responding | Leave some cores free: `--threads 4` |
| The film flickers | Use more samples. The filter works on each frame alone, so weak light can change from frame to frame. |
| FFmpeg cannot find the frames | Numbers must have no gaps. Run `scripts/check_frames.py FOLDER`. |
| PNG files are large | They are not compressed, to keep the code short. Any image program can make them smaller. |
