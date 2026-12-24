# Closing the window on a Hardcore+ hero: technical notes

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## Symptom

Close the window with a Hardcore+ hero on Linux. The log shows the save and the quit to the front end, and then only `second close after 15000 ms, closing while quitting`, the forced way out. Without a second close, `PollClose` closes the window 30 s after the quit.

## Root cause

**Verified:** `NewestMainSave` (`src/core/hotfunc/difficulty/Difficulty.cpp`) starts its search from `file_time_type{}`. In libstdc++ that is the year 2174, because its file clock counts from there, so no `mainsave.bin` was ever newer and `PollClose` never saw the save. In a test program the file's time compares as older than `file_time_type{}` and newer than `file_time_type::min()`.

## What changed

The search starts from `file_time_type::min()`.

## Verification

In the game (Linux, Vulkan), a hero set to level 5 (Hardcore+) and the window asked to close: before, it closed only at a second request, 15 s after the first. After, `saved and at the front end 1946 ms after the quit, closing the window`, 5.2 s after the request, with a new `mainsave.bin` on disk.

## Not tested

Windows, where the file clock starts in 1601 and the old start value worked (Inference).
