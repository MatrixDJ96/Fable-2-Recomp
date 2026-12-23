# Folder in place of a recomp script: technical notes

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## Symptom

`tests/native/test_recomp_scripts.cpp`, "a folder where one script should go", ends with an uncaught exception on Linux. The CI runs the native tests on Windows only.

## Root cause

**Verified:** `ReadFile` in `src/core/recomp_scripts.h` opened the path with `std::ifstream` and read it with `istreambuf_iterator`. On Windows a folder does not open. On Linux it does, and libstdc++ throws at the first read. `Sync` runs from `Fable2App::SyncRecompScripts`, which catches nothing, so the game would end at startup (**Inference**, it was not run with such a folder).

## What changed

`ReadFile` returns false for anything that is not a regular file. `Sync` then tries to replace the folder, fails, and lists the script in `SyncResult::failed`, which goes to the log.

## Verification

The native test passes on Linux and on Windows 11.

## Not tested

The game itself with such a folder.
