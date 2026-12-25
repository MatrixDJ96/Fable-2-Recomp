# Cut functions of the XML reader: overview

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## What players saw

Nothing that was reported. The game has a reader for XML texts. A declaration such as `<!DOCTYPE ...>` or a character written as `&#10;` in such a text would have stopped the game.

## What caused it

Four functions of that reader were listed with a size that was too small, so part of their code was missing from the recompiled game.

## What's different now

The four functions are complete.

## What players need to do

Nothing.
