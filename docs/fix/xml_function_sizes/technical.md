# Cut functions of the XML reader: technical notes

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## Symptom

Codegen reports nine branches as unresolved, on SDK 0.10 and 0.15. Each one is code that stops the game when it is reached. Nobody has reported it from play.

## Root cause

**Verified** in the unpacked image: the `size` of four functions in `fable_2_manifest.toml` ended before their code did.

| Function | Size before | Size | Code behind the old end |
| --- | --- | --- | --- |
| `Xml_ScanDecl_82C89840` | `0x78` | `0x1D8` | The cases of its three jump tables. `0x82C898B8`, `0x82C89960` and `0x82C89A0C` had entries of their own, whose branches back into the function were unresolved |
| `Xml_CharRefNumber_82C99CB8` | `0x180` | `0x214` | Decimal references (`&#10;`) and the check of the result |
| `Xml_CharRefNumberUtf16LE_82C99ED0` | `0x190` | `0x244` | The same |
| `Xml_CharRefNumberUtf16BE_82C9A118` | `0x190` | `0x244` | The same |

They are the Expat library's `scanDecl` and `charRefNumber`: the last three are in its encoding tables at `0x8200F704` to `0x820109C4`, next to its error texts, and the numbers they compare and return are Expat's.

## What changed

- `fable_2_manifest.toml`: the four sizes. `0x1D8` is the size XenonRecomp had. The three entries inside `Xml_ScanDecl_82C89840` are gone.
- Named: `Xml_ScanDecl_82C89840` (was `SwitchDispatch_82C89840`), `Xml_CharRefNumber_82C99CB8` (was `SwitchDispatch_82C99CB8`), `Xml_CharRefNumberUtf16LE_82C99ED0` (was `SwitchDispatch_82C99ED0`), `Xml_CharRefNumberUtf16BE_82C9A118` (was `SwitchDispatch_82C9A118`). `FUNCTION_NAMES.md` follows.

## Verification

On Windows 11 (GOTY Italy), on SDK 0.15:

- `build.cmd package`: the generated code had nine "Unresolved" branches and calls before, and has none now.
- `python tools/check_manifest_names.py --base origin/master` and `python -m pytest` pass.
- The game starts, loads a save, travels to Brightwood and closes cleanly.

## Not tested

- An XML text with a declaration or a character reference in the game. Which files the game reads with Expat is not known.
