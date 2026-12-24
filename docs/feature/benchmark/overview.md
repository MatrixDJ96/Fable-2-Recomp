# Benchmark: overview

**Status:** no commit yet · **Commits:** none · **Last checked against:** 86c7d0b

## What it does

It plays the same few minutes of the game every time and shows how fast each part ran:

- **Loading:** Bowerstone, Bowerstone Old Town, Bloodstone, Bower Lake, Brightwood and Wraithmarsh, in seconds.
- **Six films:** the camera travels through each of those regions, fast where there is room and slowly in lanes and bends. In Bloodstone it starts on the cliff over the harbour and ends at the top of the stairs.
- **Three battles** between creatures, fought by the game's own AI while the camera circles them: balverines against hobbes at Bower Lake, bandits against guards in Brightwood, and Lucien's soldiers against banshees and hollow men in Wraithmarsh. Nobody can be killed until the measuring is over, so a battle is as full at its end as at its start.

The hero, the dog and the HUD are never in the picture, and the scenes fade into each other.

For everything but the loads it gives the average frame rate, the frame rate of the slowest moments (1% low), the longest frame and the number of visible hitches.

It is a command for contributors, `tools/run_benchmark.py`. It repeats the session and prints averages. It needs nothing special in the game, so it also measures an official release, and two versions can be compared.

## What to know

- Your saves aren't changed. The command plays on a copy.
- You need at least one save.
- Leave the controls alone while it runs, about nine minutes.
- The first time, the game still prepares some graphics, so the first run doesn't count.
- Loading times can jump in steps of about five seconds, in the official release too. The game sometimes stands still on a timer of its own.

## What players need to do

Nothing. It's there for those who want to compare settings, computers or versions.
