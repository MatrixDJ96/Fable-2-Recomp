# Benchmark: overview

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## What it does

It plays the same few minutes of the game every time and shows how fast each part ran:

- **Loading:** Bowerstone, Bowerstone Old Town, Bloodstone, Bower Lake, Brightwood and Wraithmarsh, in seconds.
- **Six films:** the camera travels through each of those regions, fast where there is room and slowly in lanes and bends. In Bloodstone it starts on the cliff over the harbour and ends at the top of the stairs.
- **Three battles** between creatures, fought by the game's own AI while the camera circles them: balverines against hobbes at Bower Lake, bandits against guards in Brightwood, and Lucien's soldiers against banshees and hollow men in Wraithmarsh. Nobody can be killed until the measuring is over, so a battle is as full at its end as at its start.

The hero, the dog and the HUD are never in the picture, and the scenes fade into each other.

For everything but the loads it gives the average frame rate, the frame rate of the slowest moments (1% low), the longest frame and the number of visible hitches.

## What's different now

There are three ways to play it:

- **Benchmark in the main menu**, above Quit. It loads your newest save, plays once, goes back to the main menu and shows the results until you press A or B.
- **Benchmark in the launcher**, next to Play. It starts the game and goes straight into the same session.
- **A command for contributors**, `tools/run_benchmark.py`. It repeats the session and prints averages. It also measures an official release that doesn't have the benchmark, so two versions can be compared.

## What players need to do

Nothing. It's there for those who want to compare settings, computers or versions.

## Known issues

- Your saves aren't changed. The game blocks saving until you are back in the main menu, and the command plays on a copy. The command refuses releases before 1.7.0, which can't play on one.
- You need at least one save.
- It takes about nine minutes. Once your save has loaded, the game takes no input from the controls until the results show. Leave them alone before that, and all the time while the command plays.
- The first time, the game still prepares some graphics, so play it twice and take the second result. The command doesn't count its first run.
- Loading times can jump in steps of about five seconds, in the official release too. The game sometimes stands still on a timer of its own.
