# Cloud rendering

Only when your own computer needs too long.

## Plan a cloud render without surprises

```text
Help me plan a cloud render. Do not start anything and do not spend anything.
Film: [2640] frames, [1920x1080]. One frame takes [seconds] seconds on [number] cores.
1. Give the total core-hours and the cost for two services, using their current official price pages. Show the links.
2. Split the frames into batches that can be repeated safely if one fails.
3. Propose a spending limit, a test with two frames, and a check that every frame exists.
4. Keep keys and tokens out of code, logs and Git.
Wait for my written approval before any paid step.
```

## Check that two computers draw the same picture

```text
I will render frames [0-1977] on one computer and [1978-2639] on another.
Render frame [1978] on both. Compare the two pictures and report the largest and the average difference per pixel.
If they differ, find out why (compiler, processor, library version, thread count) before I render the rest.
```
