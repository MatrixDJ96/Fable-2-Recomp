# Photo mode move speed: technical notes

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## Symptom

Set `[photo_mode] move_speed` to 8 and open photo mode: Camera Speed shows 4.0 m/s.

## Root cause

**Verified:** on entry `fable2_photo_mode.h` takes the value of the config only while `Settings::move_speed` is 0 or less, and its default was 4.0.

## What changed

`src/input/photo_mode_state.h`: the default is 0, which means "take the config's". The config's own default stays 4.0.

## Verification

In the game (Linux, Vulkan) with `move_speed = 8.0`, photo mode opened: Camera Speed starts at 4.0 m/s before the change and at 8.0 m/s after it.

## Not tested

Windows.
