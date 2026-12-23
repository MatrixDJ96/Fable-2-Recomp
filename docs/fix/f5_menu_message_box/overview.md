# F5 menu dead after a message box: overview

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## What players saw

After any message box or menu box closed, including the F5 menu's own, the choice being made in the F5 menu was lost and F5 did nothing until the next save was loaded.

## What caused it

A clean-up that ends old scripts restored from a save also runs when a box closes, and it ended the live F5 menu with them.

## What's different now

The clean-up leaves the live F5 menu alone. Scripts restored from an old save are still ended.

## What players need to do

Nothing.
