# Tiny photo mode text on discs without English: technical notes

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## Symptom

On GOTY Italy photo mode and the difficulty cards use ImGui's own font, and the log says `[photo-mode] menu font gui_large.bft not loaded (not found)`.

## Root cause

**Verified:** the app tried `data/language/{en-uk,en-us,en}/fonts/` only. That disc has `data/language/it-it` alone.

## What changed

`gamefont::LanguageFolders` (`src/core/photo_mode_font.h`) lists the three English folders first, then every other folder of `data/language` by name. **Inference:** the font files of all languages have the same layout; only `it-it` was tried.

## Verification

- `tests/native/test_photo_mode_font.cpp` (new): a disc with one language, English before the others, and no game data. It passes on Windows 11.
- In the game (Linux, Vulkan, GOTY Italy): photo mode and the cards show the game's font.

## Not tested

The game on Windows. A disc with several languages and no English.
