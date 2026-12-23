# F5 Morality / Purity box: technical notes

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## Symptom

F5, Morality / Purity, choose "Max Good Morality": the box opens again with "Max Evil Morality" highlighted, and one more A sets that.

## Root cause

**Verified:** `GUI.DisplayMenuBox` takes only the labels and highlights the first one.

## What changed

`src/lua/modifyMoralityPurity.lua`: `open_menu` takes the item to put on top, rotates the labels to start there, and turns the answer back into an index of `ITEMS`. `run` passes the last choice.

No game function was hooked or named.

## Verification

- `python -m pytest`: the same result before and after.
- In the game (Linux, Vulkan, GOTY Italy): each preset sets its value, and the box opens again on it.
- On Windows 11 with the 1.7.0 release (SDK 0.10), "Max Good Morality" and then A once more, morality read with `Stats.GetMorality`: -1000 with the old script, 1000 with this one.
