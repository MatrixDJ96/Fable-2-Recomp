# ReXGlue SDK 0.15: overview

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## What it does

The game runs on the ReXGlue SDK, the part that stands in for the Xbox 360: graphics, sound, controllers, files and threads. This moves the project from SDK 0.10 to SDK 0.15, with the project's own additions to the old SDK (speed, shadows, dog fur, frame limits, photo mode filters and more) carried over.

## What's different now

- **More files next to the game.** The runtime and the renderer are now about 20 smaller files (`rex…`) and SDL3. All of them belong to the game: don't delete them or mix them with another version.
- **Both renderers in every Windows build.** The launcher's Renderer dropdown works as before.
- **Settings have longer names inside the SDK.** The game's F4 menu saves `vsync` as `vsync` in the `[gpu]` section of `fable_2.toml`, for example. The names in [the settings map](technical.md#settings-map) still work there and on the command line: the launcher's, the game's own and those in the README. Any other setting of the SDK needs its new name, and a few are gone.

The saves folder, `fable2_config.toml` and the launcher's settings keep their format.

## What players need to do

Nothing. If you set environment variables yourself, use the new names: `REX_VSYNC` is now `REX_GPU_VSYNC`, and the old one is ignored.

## Known issues

- **On Windows the game has only had short, scripted runs**, with both renderers. Long play has not been tried. What was checked is in [technical.md](technical.md#windows-only-and-still-open).
- On Linux, long play and co-op still need checking.
