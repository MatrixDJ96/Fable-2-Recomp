# F5 menu dead after a message box: technical notes

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## Symptom

Open the F5 menu, choose an entry that opens a box, and close it. The entry has no effect and F5 no longer opens the menu until a save is loaded.

## Root cause

- **Verified:** `console::service_world_thread` runs `console_pump.lua` when `FINISHED_TRANSITIONING_TO_GAME` fires. The event fires after a load, and also when a menu or message box closes.
- **Verified:** `retire_old_scripts` in `console_pump.lua` ends every running script that carries an `_G` field and has no `_Name` or `QuestName`. The F5 menu's own script (`F5.lua`) looks exactly like that.

## What changed

- `src/lua/F5.lua` keeps its script in `__f5_menu_state.script`.
- `src/lua/console_pump.lua` skips that script. A load clears the Lua globals, so a script that a save brought back never matches it and is still ended.

No game function was hooked or named.

## Verification

- `python -m pytest`: the same result before and after.
- In the game (Linux, Vulkan, GOTY Italy): with the original scripts the menu dies as described; with the change its entries work and F5 opens it again.

## Not tested

Windows.
