# Pipeline list: technical notes

**Status:** no commit yet · **Commits:** none · **Last checked against:** 3d3e8ef

## Goal

No stall on something drawn for the first time, on a computer that never ran the game.

## Design

**Verified** in the SDK's sources and in the game's files. The SDK keeps these files in `cache/shaders/shareable`: `4D5307F1.xsh`, the game's shaders, which both drivers use, and one file per driver with the state of each pipeline and the hashes of its shaders, `4D5307F1.fbo.vk.xpso` for Vulkan and `4D5307F1.rtv.d3d12.xpso` for D3D12. At start it compiles every pipeline of the driver in use. So a filled cache is all it takes, but the first file is the game's code and can't be shipped.

`assets/pipelines.vk.bin` and `assets/pipelines.d3d12.bin` have the pipelines and, instead of each shader, a recipe:

1. `AddPipelineList` (`src/core/fable_2_app.h`, from `OnPreSetup`, before the SDK opens the cache) reads the list.
2. For each shader the cache lacks, `src/core/pipeline_list.h` copies the code from the player's own `data/Shaders/ShadersRelease.sbk` and puts in the dwords the game changes when it binds the shader. These are vertex fetch instructions, which take the layout of the vertex buffer in use. Pixel shaders are in the bank as they are.
3. The code has to match a checksum, so another edition's bank gives nothing instead of wrong code.
4. Both files are written again, each through a second file, only when something was missing. The player's own entries stay.

A cache with an older version in its header, such as that of 1.7.0 after an upgrade, starts again as the list's: the SDK would empty it. One with a newer version is left alone. The list carries the header of the SDK that recorded it, so after a change of `PipelineDescription::kVersion`, `Modification::kVersion` or `ShaderStoredHeader::kVersion` it does nothing until it is made again.

### The shader bank

`ShadersRelease.sbk` has an index with the names of the shader constants, then 147 blocks: a big-endian size and a zlib stream that ends with a sync flush instead of an end mark. Unpacked they are 1.8 MB with 583 shader containers.

### The files

Both have the same layout, little-endian: `F2PL`, the size of a pipeline record (68 for Vulkan, 72 for D3D12), the number of shaders and of pipelines, the headers of the two cache files (8 and 12 bytes). Then the shaders: the SDK's hash, size in dwords with the type in the top bit, offset in the unpacked bank, FNV-1a checksum, number of changed dwords and those (index, value). Then the pipeline records as the SDK writes them.

### Making it again

1. Play with the build, or let a script play: every region by day and by night, and the enemies.
2. `python tools/make_pipeline_list.py --driver vk --game <folder with data/> <data folder>/cache/shaders/shareable ...`, with as many caches as there are. The same with `--driver d3d12` for caches made with D3D12: the two drivers describe a pipeline differently, so each needs a tour of its own.

The present lists come from the 18 places of `travel` and 59 levels loaded by name, each by day and night, the session of `tools/scenarios/benchmark.txt`, and more kinds of enemies (beetles, highwaymen, Lucien's guards, hobbe casters and snipers). The Vulkan one also has the caches of earlier test sessions.

| | Shaders | Pipelines |
| --- | --- | --- |
| Vulkan | 239 of 250 | 743 of 774 |
| D3D12 | 227 of 229 | 737 of 756 |

The other shaders are not in the bank (**Verified**). **Inference:** they are small ones built into the program, needed at every start anyway.

## What changed

- `src/core/pipeline_list.h`, `src/core/pipeline_list.cpp` (new), `src/core/fable_2_app.h`.
- `tools/make_pipeline_list.py`, `assets/pipelines.vk.bin`, `assets/pipelines.d3d12.bin` (new); `CMakeLists.txt` and `tools/package_release.py` put the lists next to the program.

## Verification

- `tests/native/test_pipeline_list.cpp`, `tests/tools/test_make_pipeline_list.py` (new).
- In the game on Windows 11 (GOTY Italy, RTX 5070 Ti, 1x, two games side by side except for Vulkan without the list), the camera films through Bowerstone, Old Town, Bloodstone and Bower Lake and the battle there, with no shader cache and an empty NVIDIA cache (a copy of the program under a new name has one of its own). Frames longer than 50 ms:

  | | Frames | Longest |
  | --- | --- | --- |
  | D3D12, without the list | 36 | 798 ms |
  | D3D12, with the list | 0 | 16 ms |
  | Vulkan, without the list | 30 | 804 ms |
  | Vulkan, with the list | 0 | 31 ms |

  The first start compiles for about 5 s with either driver, a later one for less than 0.1 s.
- The same in the game on Linux (Vulkan, GOTY Italy, RTX 5070 Ti, 4K at 3x, `draw_distance` at 2), one whole pass of the benchmark: no frame longer than 50 ms, the longest 45 ms. The first start added 239 shaders and 743 pipelines and compiled for 3.9 s.
- An earlier Vulkan list, in the game (Linux, Vulkan, GOTY Italy, RTX 5070 Ti, 4K at 3x), one pass of the benchmark with no shader cache and an empty NVIDIA cache, as at the first start on a new computer. Frames longer than 50 ms in its films and battles:

  | | Frames | Longest |
  | --- | --- | --- |
  | without the list | 29 | 692 ms |
  | with the list | 0 | 32 ms |

  The list also holds what these passes met, so this shows what a complete list does, not that this one is complete. The list before that one, made without them, left one frame of 473 ms: a shader of Bowerstone that the tour had missed.
- That first start compiles for 3.7 s. A later one takes about 0.02 s with the driver's cache filled.

## Not tested

- Drivers other than NVIDIA's.
- Another edition of the game. When its bank differs, the log says how many shaders were not found.
- `gpu.d3d12.render_target_path = "rov"` and `gpu.vulkan.render_target_path = "fsi"`: they keep files of their own, for which no list was made.
