# Animation validation

A machine should look right in every frame, not only at the start and the end.

## Animate one machine

```text
Animate one machine in this scene: [for example, a roof that opens like petals].
Give me a start time, an end time and a rest at the end.
Parts must turn around real hinges, never pass through each other, and start and stop gently.
Everything must depend only on the time of the frame: no clock, no random numbers without a seed.
Draw five stills across the movement so I can check it before the full preview.
```

## Turn notes into fixes

```text
Here are my notes on the preview, with times:
[0:02 the camera is too close to the tower]
[0:05 the roof opens before we can see it]
For each note: find the cause, suggest the smallest fix, and tell me what else it could affect.
Wait for my approval. Then change one thing at a time and render only the affected seconds at 640 pixels wide.
```
