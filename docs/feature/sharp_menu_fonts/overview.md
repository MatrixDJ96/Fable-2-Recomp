# Sharp menu fonts: overview

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## What it does

The game's text is made of pictures of letters drawn for 720p, so at 1440p or 4K they are enlarged and look soft. At start-up the recomp draws those pictures again for your internal resolution, from the TrueType file of the same typeface, **Maiandra GD**.

## What's different now

With the font on your computer, menus, subtitles, place names, photo mode and the difficulty cards have sharp letters. Text keeps its size, position and line breaks. Without the font, or at 1x, nothing changes.

## What players need to do

Have `MAIAN.TTF` on the computer. Microsoft Office installs it, so many Windows systems have it already. Otherwise put a copy in `assets/fonts` next to the game (on Linux, `~/.local/share/fonts` works too). It is a commercial font, so the recomp can't ship it.

## Known issues

- Letters that Maiandra GD doesn't have (Cyrillic, some Central European ones, the gold coin) are enlarged from the game's picture, so they are smoother but not as sharp.
