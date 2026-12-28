# Camera planning

Judge the camera on plain shapes first.

## Improve the camera only

```text
Look only at the "camera" lines in [configs/island_town.cfg]. Do not change the objects or the light.
Plan one continuous move for [12] seconds: where it starts, what it reveals, where it rests.
Use as few keys as possible.
Then run "p3rt path" and read the CSV file: report the closest distance to a surface and any sudden change of speed.
Draw a small clay preview so I can judge it.
```

## Find out why a move feels wrong

```text
This camera move feels [rushed / shaky / empty] at about [0:06].
Use the camera CSV file. Compare speed, turning speed and distance to the subject in the second before and after.
Name the most likely cause in one sentence, then suggest one change to one key.
Do not change anything until I agree.
```
