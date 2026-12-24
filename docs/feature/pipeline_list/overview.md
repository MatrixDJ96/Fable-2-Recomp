# Pipeline list: overview

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## What it does

The game stalls for a moment the first time it draws something new, because the graphics driver still has to prepare it. What was seen once is prepared at the next start. The recomp now comes with a list of what the whole game draws, collected in a tour of its regions and battles, and prepares all of it at the first start.

## What's different now

The first visit to a place and the first fight with an enemy are smooth. The first start takes a few seconds longer; later starts don't.

## What players need to do

Nothing. The recomp fills the list in with your own game files.

## Known issues

- Things the tour didn't meet, such as some spells, trolls and story scenes, can still stall once.
