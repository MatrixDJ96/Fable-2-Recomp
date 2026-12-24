# Draw distance: technical notes

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## Goal

Less pop-in of entities (R14 in `docs/feature/qol_candidates/`).

## Design

**Verified** in the unpacked image and in the game:

- An entity's graphics have a `MaxDrawDistance`. `EntityGraphics_LoadDrawDistances_825470E0` reads it when the entity is made and multiplies it by one of four factors in `.data`, all 1.0:

  | Address | Entities | Lua |
  | --- | --- | --- |
  | `0x83319368` | static | `Debug.SetStaticEntityDrawDistanceMultiplier` |
  | `0x8331936C` | animated | `Debug.SetAnimatedEntityDrawDistanceMultiplier` |
  | `0x83319370` | villagers | `Debug.SetVillagerDrawDistanceMultiplier` |
  | `0x83319374` | creatures | `Debug.SetCreatureDrawDistanceMultiplier` |

- The Lua functions store the factor and go through the entities that exist already. The game's scripts never call them.
- `BillboardDistance`, `LodDistance` and `FadeInDistance` are read there too, without a factor.
- Terrain, trees and houses look the same with any factor.

## What changed

- `[patches] draw_distance` (1 to 10, default 1): `src/core/fable2_config.h`, `fable2_config.cpp` (template and reader), `config/fable2_config.toml`.
- `ApplyDrawDistance` (`src/core/fable2_patches.cpp`, from `OnTitleLaunch`) writes the factor to the four addresses before the game starts, when all of them hold 1.0. Nothing is hooked.
- Named: `EntityGraphics_LoadDrawDistances_825470E0` (new entry).

## Verification

In the game (Linux, Vulkan, GOTY Italy, RTX 5070 Ti, 4K at 3x), the same view after loading the region with each factor, frame rate with the 1% low in brackets, one five-second window each:

| View | 1 | 2 | 3 |
| --- | --- | --- | --- |
| Bloodstone from the cliff | 85.6 (62.8), again 83.9 (59.7) | 71.2 (51.9) | 63.0 (41.9) |
| Bowerstone's gate | 86.6 (67.1) | 82.0 (58.9) | 77.3 (54.8) |
| Bower Lake from the hills | 77.7 (69.0) | 75.7 (60.6) | 75.0 (58.8) |

These views used the Lua functions. With `draw_distance = 3.0` in the settings file the four addresses hold 3.0 after the start; with `50` the log says it is out of range and 1.0 is used.

## Not tested

- Windows and D3D12. Nothing in it depends on the renderer.
- A long session at a high factor, factors above 5, and memory use.

## Follow-ups

- A launcher row and an F4 settings entry.
