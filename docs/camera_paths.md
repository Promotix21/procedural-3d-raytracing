# Camera paths

Each line in a `.cfg` file is one key:

```text
# time   eye x y z        look at x y z     field of view
camera = 0     -78 15 -62     0  9  0      34
camera = 4     -44 13 -46     0 10  0      40
```

`x` goes right, `y` goes up, and one unit is about one metre. The camera follows a smooth (Catmull-Rom) curve through the keys and comes to rest at both ends.

## A routine that works
1. Write two keys: the first picture and the last picture. Draw both as stills.
2. Add a key in the middle only if the curve does not go where you want.
3. Look at plain shapes: `scripts/preview.sh configs/island_town.cfg clay`
4. Check the numbers:

```bash
./build/p3rt path configs/island_town.cfg camera.csv
```

The last column is the distance to the nearest surface. If it comes close to zero, the camera flies through something. The command tells you which frame is the closest.

## Common problems
| You see | Try |
|---|---|
| The move starts and stops in the middle | Remove a key, or give the keys more even times |
| It feels rushed | Keep the path, spread the times |
| Everything seems far away | Come closer and lower instead of making the lens longer |
| The viewer does not know where to look | Keep the look-at point still while the camera moves |
