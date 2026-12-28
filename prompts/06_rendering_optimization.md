# Rendering optimization

Measure first. The slow part is often not where you expect it.

## Light the scene

```text
Improve only the light and materials in this scene.
1. Plain grey materials first: one sun, one soft sky, clear shadows. Show me one still.
2. Then give each surface a believable material: stone, metal, glass, water.
Keep the most important object the brightest or the clearest thing in the frame.
Use only textures I name. List each one with its licence in THIRD_PARTY_NOTICES.md.
```

## Make it faster without changing the picture

```text
This frame takes [40] seconds: [command].
Measure where the time goes before you change anything: building the world, building the tree, tracing, filtering, writing.
Suggest up to three changes, with the gain you expect from each.
Make them one at a time. After each one, run the tests, compare the picture with the old one pixel by pixel, and tell me the measured time.
Undo any change that does not help.
```
