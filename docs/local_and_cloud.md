# On your computer or in the cloud

## Work small first
| Step | Command | For |
|---|---|---|
| Shapes | `scripts/preview.sh configs/island_town.cfg clay` | Camera and timing |
| Light | `scripts/preview.sh configs/island_town.cfg ray` | Shadows and composition |
| One good still | `p3rt still ... --spp 64 --denoise` | Materials |
| The film | `scripts/film.sh` | Only when everything else is right |

## Know the time before you start

```bash
scripts/estimate.py configs/island_town.cfg --size 1920x1080 --spp 64 --frames 288
```

If the answer is one night, use your own computer. `scripts/film.sh` can be stopped and started again. It keeps the finished frames.

## Split the work
Any computer can draw any range:

```bash
./build/p3rt frames configs/island_town.cfg frames --frames 0-143   --size 1920x1080 --spp 64 --denoise
./build/p3rt frames configs/island_town.cfg frames --frames 144-287 --size 1920x1080 --spp 64 --denoise   # on another machine
scripts/check_frames.py frames 288
```

Copy all frames into one folder, check them, then make the video.

## If you rent computers
This works with any service that runs a Linux container with many processor cores. You do not need a graphics card for this project.

- **Look up the current price** for a processor core and for memory. Many services charge for both.
- **Set a spending limit** before the first job.
- **Test two frames.** Compare one of them with the same frame from your own computer.
- **Make batches of a few minutes.** If one fails, you repeat only that one.
- **Keep keys out of the code.** Use the secret store of the service, never a file in Git.
- **Delete the stored frames** after you have downloaded and checked them.

## What the film took
| | |
|---|---|
| Film | 110 seconds, 2,640 frames, 1920 x 1080, 64 samples per pixel on average |
| Estimate | about 536 core-hours |
| Laptop | AMD Ryzen 5 5600H with 6 cores, GTX 1650 with 4 GB, 16 GB of memory |
| Modal | 1,978 frames, processor only |
| Claude Duet (remote environment) | 662 frames |
| Measured Modal use | $27.54, paid with credits |

On six cores the same work would take about four days without a break. The laptop was also in use for other projects, so the final frames went to the cloud. The previews were made on the laptop.
