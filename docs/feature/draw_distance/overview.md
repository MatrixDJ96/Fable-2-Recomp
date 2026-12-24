# Draw distance: overview

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## What it does

The game fades out crates, boats, ruins, creatures and people quite close to the camera, to stay fluid on the Xbox 360. A new setting makes them stay visible further away.

## What's different now

`draw_distance` in the `[patches]` section of `fable2_config.toml` multiplies the game's own distances, from 1 to 10. At 3 you see the crowd behind Bowerstone's gate, the cargo and boats in Bloodstone's harbour and the ruins in Bower Lake from the hills. The default is 1, the game's own distances.

## What players need to do

Set `draw_distance = 2` or `3` and start the game again.

## Known issues

- More is drawn, so the frame rate drops: by a few percent in open country, by a tenth in a town and by a quarter in a wide view over a harbour town at 3.
- The distance at which a model changes to a simpler one stays the same.
