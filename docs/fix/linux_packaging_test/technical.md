# Linux packaging test: technical notes

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## Symptom

`python -m pytest`: `test_should_leave_no_appdir_behside_the_release` in `tests/tools/test_package_release.py` fails on Linux when the temporary folder is on tmpfs. The files are right, their order is not.

## Root cause

**Verified:** `Path.iterdir()` gives no order, and the test compared it with a sorted list.

## What changed

The test sorts the names. `tools/package_release.py` is unchanged.

## Verification

`python -m pytest` on Linux with `/tmp` on tmpfs: the test fails without the change and passes with it, 742 passed. On Windows 11 it passes too.

## Not tested

Other file systems: the order of the listing depends on them, and the test no longer does.
