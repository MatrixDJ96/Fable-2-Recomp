# ReXGlue SDK 0.15: technical notes

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## Goal

Run the game on ReXGlue SDK 0.15.0 with the features it had on the project's fork of SDK 0.10.

## Design

| SDK 0.10 | SDK 0.15 |
| --- | --- |
| `generated/rexglue.cmake` | `rexglue_project` and `rexglue_setup_target` from the SDK package |
| CMake target `fable_2_recomp` | `fable_2_recompiled` |
| Codegen, then a second configure on a fresh tree | One build: the generated `sources.cmake` is a configure dependency |
| `rexruntime` and the plugin `rexgpu-xenos` | Libraries, modules and drivers next to the exe (see Runtime files) |
| A separate Vulkan plugin build (`tools/build_sdk_vulkan.cmd`) | Every Windows build has both drivers; `gpu.driver` picks one |
| `REXCVAR_DEFINE_*` in `src/main.cpp`, flat names | `REX_SETTING` in `src/core/fable2_settings.h`, scoped names |
| SDK cvars set in `src/core/fable_2_app.h` | `ConfigureEngine` in `src/core/fable2_engine_settings.h` |
| Mouse look read how far the cursor moved | It reads the locked mouse's motion, with `SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE` on: the system's pointer speed and acceleration still apply |
| The global lock behind `mfmsr`/`mtmsrd` | Only a bit of `ctx.msr`, see `docs/reference/hotfunc_overrides.md` |

**Verified** in the SDK's sources, in the generated code and in the game, where nothing else is said.

A mid-asm hook that needs `r1` takes `ctx` instead of a register, because 0.15 does not pass `r1` to hooks.

**Manifest.** A function entry inside the body of another function splits that function in 0.15: the first half ends in a call to the second. 186 entries do this, all from the function-pointer scan. 168 are kept. The other 18 are gone from `fable_2_manifest.toml`, because codegen leaves a branch across the split unresolved, and the game stops when it reaches one: `0x82CA4DE4`, `0x82CA4DFC`, `0x82CA5004`, `0x82CA5064`, `0x82CA8128`, `0x82CAB2B8`, `0x82CAB2D4`, `0x82CB4938`, `0x82CB4974`, `0x82CB49B0`, `0x82CB49C0`, `0x82CB8ECC`, `0x82CB8F00`, `0x830033E0`, `0x83003414`, `0x83040FEC`, `0x8304100C`, `0x8304101C`. `0x82BE9F3C` is new: a branch lands on it and it belongs to no function.

The kept entries need two fixes of ours in the SDK's codegen. Without them the first half of 8 functions called the wrong function (the game crashed at the start), and `0x830F0914` was cut after a debug print. The 9 branches codegen left unresolved on 0.10 as well are [another fix](../../fix/xml_function_sizes/technical.md).

### Runtime files

`tools/package_release.py` lists them (`SDK_LIBRARIES`, `WINDOWS_LIBRARIES`), after "Runtime Files" in the SDK's `docs/site/pages/reference/cmake.md`:

- **Linked:** `rexbase`, `rexppc`, `rexkernel`, `rexapp`.
- **Modules, loaded by name at startup:** `rexfilesystem`, `rexhid`, `rexapu`, `rexui`, `rexgpu`, `rexxam`, `rexxbdm`. The game stops when one is missing.
- **Drivers:** `rexgpu-xenos-vulkan`, `rexgpu-xenos-null`, `rexapu-sdl3`, `rexhid-sdl3`, `rexui-sdl3`, and on Windows `rexgpu-xenos-d3d12` and `rexhid-xinput`.
- **SDL3:** `SDL3.dll`, or `libSDL3.so.0` on Linux.
- **`TracyClient`:** only when the SDK was built with Tracy, which `build.sh` and `tools/build_runtime_sdk.cmd` turn off.

### Settings

The last one wins: SDK default, what the game sets (`seed_cvar` and `ConfigureEngine`, from `Fable2App::OnConfigure`), `fable_2.toml`, `REX_*` environment, command line, runtime (F4 menu, console).

The environment variable is the full name in capitals with `_` for `.`: `REX_GPU_VSYNC`, `REX_FABLE2_MOUSE_LOOK`. The old names don't work there. They do on the command line and in `fable_2.toml`, except `disable_msaa`: it belongs in `fable2_config.toml`, and on the command line it is `--fable2.disable_msaa`.

#### Settings map

| Old name | Setting | Note |
| --- | --- | --- |
| `game_data_root` | `title.game_root` | |
| `update_data_root` | `title.update_root` | The old name works on the command line only |
| `resolution`, `window_width`, `window_height`, `fullscreen`, `fullscreen_exclusive` | the same under `ui.` | |
| `vsync` | `gpu.vsync` | |
| `frame_limit` | `gpu.xenos.guest_frame_limit` | How many frames the game may finish |
| `frame_limit_vblank_sync`, `frame_limit_vblank_offset_ms`, `frame_limit_at_vdswap`, `hdr_output` | the same under `gpu.xenos.` | |
| `host_frame_limit` | `gpu.frame_limit` | How often a picture is shown. **Not** the old `frame_limit` |
| `guest_vblank_pacing` | `gpu.vblank_rate` | `false` is `1000`, `true` is `0` (the rate of the console's video mode) |
| `resolution_scale` | `gpu.resolution_scale_x`, `gpu.resolution_scale_y` | |
| `anisotropic_override` | `gpu.anisotropic_override` | |
| `swap_post_effect` | `gpu.xenos.swap_post_effect` | |
| `d3d12_adapter`, `vulkan_device` | `gpu.d3d12.adapter`, `gpu.vulkan.device` | |
| `render_target_path_d3d12`, `render_target_path_vulkan` | `gpu.d3d12.render_target_path`, `gpu.vulkan.render_target_path` | |
| `gpu_plugin` | `gpu.driver` | `xenos` is `any`, `xenos-vulkan` is `vulkan` |
| `user_language` | `kernel.user_language` | |
| `gpu_sync_at_frame_start`, `clear_memory_page_state` | the same under `gpu.xenos.` | |
| `faster_loading`, `idle_boost`, `stall_boost` | the same under `runtime.` | They no longer change while the game runs |
| `audio_output_channels` | `apu.force_stereo`, `apu.sdl.force_surround` | No old name. `stereo` turns the first on, `surround` the second |
| `wait_reg_mem_poll_us` | `gpu.xenos.wait_reg_mem_poll_us` | No old name. The SDK's default is `1000`; the game sets the `200` it had |
| `skip_depth_clear_transfers` | `gpu.xenos.skip_overwritten_depth_transfers` | No old name |
| `pace_to_guest_vblank` | none | `tools/run_profiler.cmd` sets `gpu.frame_limit` to the vblank rate |
| the game's own (`mouse_look`, `f5_lua_path`, ...) | the same under `fable2.` | |

Some settings of the 0.10 fork have no counterpart: `texture_recheck_after_load` (0.15 always does it), `async_pipeline_wait_timeout_ms` (the wait has no limit), `shared_memory_protect_ahead` (fewer `mprotect` calls, not carried over), `frame_recorder`, `log_guest_fps`, `load_timer` and `diag_load_profile`.

`AddOldNames` maps the names one to one. `BindLegacySettings` passes on the three that need more (`resolution_scale`, `guest_vblank_pacing`, `gpu_plugin`).

#### Old and new name in one file

The launcher and `recomplauncher.json` write the old names. The F4 menu's "Save to config" writes the new ones, in tables, and removes the old ones. When the file has both, the name the menu does not write wins, because it was added after the last save.

- The launcher reads both forms (`LauncherConfigFile.ReadGameValues`, names in `GraphicsSettings.EngineNames`). `launcher-settings.toml` still wins over `fable_2.toml` there, so a graphics change made in the F4 menu lasts until the next save from the launcher.
- The game's own settings are saved under their old bare names (`SaveUnderAlias`), because `LauncherConfigFile.RemoveKeys` clears them only in that form.

## What changed

- `thirdparty/rexglue-sdk`: the merge of 0.15.0 and the fork's features on top of it.
- `src/core/fable2_settings.h`, `src/core/fable2_engine_settings.h` and `src/input/input_driver.h` (new); the hooks, the overrides and the launcher follow the new SDK.
- `generated/rexglue.cmake` is gone, the SDK package brings its own.
- Gone, because 0.15 has what they did: `src/vulkan_smoke.cpp`, `tools/build_sdk_vulkan.cmd`, `tools/setup_sdk_src.cmd`, `tools/vulkan_sdk/`, `thirdparty/rexglue-sdk-local.patch`, `thirdparty/rexglue-sdk-submodule-pins.txt`, and the Vulkan headers of the smoke test in `thirdparty/vulkan/` and `thirdparty/vk_video/`.

## Verification

On Linux (Vulkan, GOTY Italy, 4K at 3x):

- `python -m pytest`, the native tests compiled by hand and the SDK's unit tests without a pad connected (`~[sdl3]`) pass, except a benchmark in the SDK's `test_memory.cpp` that can't measure itself. The native tests of the 0.10 fork's own classes (clocked audio sink, frame limiter, present rate limiter, guest frame meter) are gone with those classes.
- Every one of the 168 kept entries: the function before it calls it, unless it ends in a branch, a return or a call that never returns.
- All ten files in `tools/scenarios`, and all 18 places of `travel` in one six minute session.
- Saving, a clean exit and loading that save. Closing the game while the render thread waits for the GPU needed a stop check in the frame limiter override (`StopPoint` in `hotfunc_yield.h`).
- A virtual Xbox pad, resizing the window at 1x, and a round of each of the three pub games, Keystone with the mouse.
- With the 168 entries, in the game: the mouse camera (600 pixels turned it by 35.7 degrees, 36 expected), WASD and the pause menu, a setting changed in the F4 menu, the hero's position and the money in the F5 menu, photo mode with a 3840x2160 screenshot, and a level picked on the difficulty cards (F8).
- Speed at the start of a save with `FABLE2_FPS_METER=1`: 90 fps, 1% lows of 73 to 75, the same as without the entries. At another spot 0.10 and 0.15 both gave 85.5 fps, with 1% lows of about 71.
- Speed against the official 1.7.0, same save and settings, Vulkan, 4K at 3x, average of two or three runs, with the fixes of the later branches in the build. The last nine rows are the parts of `tools/run_benchmark.py`, played in a hidden window:

  | Scene | 1.7.0 fps (1% low) | 0.15 fps (1% low) |
  | --- | --- | --- |
  | Standing at the start of a save | 88.0 (74.8) | 90.1 (74.5) |
  | Standing in Bowerstone | 76.1 (56.6) | 82.0 (58.7) |
  | Standing in Brightwood | 64.8 (55.6) | 69.4 (58.4) |
  | Standing at Bower Lake | 69.2 (60.9) | 75.8 (66.4) |
  | Camera film through Bowerstone | 75.9 (57.1) | 87.5 (63.4) |
  | Camera film through Old Town | 82.5 (65.5) | 90.6 (71.4) |
  | Camera film through Bloodstone | 84.0 (65.1) | 91.2 (71.2) |
  | Camera film at Bower Lake | 75.4 (65.7) | 78.7 (69.0) |
  | A battle at Bower Lake | 68.0 (58.2) | 74.7 (65.2) |
  | Camera film through Brightwood | 72.4 (62.7) | 74.7 (65.2) |
  | A battle in Brightwood | 68.3 (58.5) | 72.3 (62.0) |
  | Camera film through Wraithmarsh | 90.3 (73.3) | 90.4 (73.3) |
  | A battle in Wraithmarsh | 64.1 (50.7) | 69.7 (52.6) |

  In the same runs a region loaded in 3.2 to 3.6 s on 1.7.0 and in 2.4 to 3.0 s on 0.15. In both, a load can also stand still for 5, 10 or 15 seconds.
- Stutter the first time an object fades, with an empty NVIDIA shader cache: before the fix in the SDK, a session with the camera films through Bowerstone and Old Town had seven frames of 117 to 331 ms, each waiting for one pipeline. With it there are none, and the same views look the same. What still stalls is a shader the game has never used before: in the first run of the benchmark four frames of up to 523 ms, all in the battle at Bower Lake.
- `dotnet run --project tests/Fable2.Launcher.ConfigTests -c Release` passes.
- Every setting the 1.7.0 launcher writes is read, also with values of an earlier F4 save in the file.
- The Linux package list has every library that a 0.15 build needs.

On Windows 11 (GOTY Italy, 4K at 3x, RTX 5070 Ti):

- `build.cmd package`, `python -m pytest`, the launcher tests and `tests/run_native_tests.cmd` pass.
- With D3D12 and with Vulkan: start, loading a save, travel to Brightwood and Bowerstone, screenshots, and a clean exit.
- Speed against the official 1.7.0 with `tools/run_benchmark.py`, same save and settings, average of two runs, fps (1% low):

  | Scene | D3D12 1.7.0 | D3D12 0.15 | Vulkan 1.7.0 | Vulkan 0.15 |
  | --- | --- | --- | --- | --- |
  | Camera film through Bowerstone | 74.3 (60.7) | 84.4 (68.3) | 73.9 (60.0) | 82.3 (68.0) |
  | Camera film through Old Town | 79.7 (66.7) | 89.9 (76.5) | 80.9 (67.4) | 89.1 (76.8) |
  | Camera film through Bloodstone | 82.8 (69.9) | 91.1 (78.3) | 83.9 (70.3) | 88.2 (75.0) |
  | Camera film at Bower Lake | 78.9 (67.8) | 81.2 (72.7) | 75.4 (66.8) | 79.1 (71.4) |
  | A battle at Bower Lake | 71.5 (59.8) | 75.6 (66.4) | 69.0 (60.8) | 75.6 (66.2) |
  | Camera film through Brightwood | 73.6 (63.4) | 73.8 (64.8) | 73.2 (64.6) | 76.0 (68.0) |
  | A battle in Brightwood | 69.7 (58.2) | 72.5 (60.6) | 70.4 (61.0) | 74.1 (64.2) |
  | Camera film through Wraithmarsh | 89.9 (78.3) | 92.1 (78.4) | 88.8 (78.0) | 89.4 (79.7) |
  | A battle in Wraithmarsh | 60.7 (51.7) | 66.6 (55.4) | 65.3 (56.0) | 66.5 (57.1) |

  A region loaded in 3.2 to 4.2 s on 1.7.0 and in 2.5 to 3.6 s on 0.15. In the first run with D3D12, with an empty shader cache, the film through Bowerstone had 23 frames over 50 ms, the longest 635 ms; in the later runs none.

The same as on 0.10: the left part of the HUD is cut off at 4:3, and the dog is black with `realtime_texture_morphing` off.

### Windows only and still open

The project's additions to the D3D12 driver of the old SDK are ported to 0.15. They have run in the game on Windows 11 with an RTX 5070 Ti, at 3x and at 1x with MSAA, most of them on a scene held still in photo mode, switched on and off with `cvar`:

- Seen to work, and to look the same as with Vulkan: screenshots (`shot`), the photo mode color grade (Sepia), the shader constant overrides (a 12 times wider shadow filter, the outline of place names).
- Ran with the same picture on and off, and no error in the log: CPU terrain and skinning, the GPU sync at the start of a frame, the absolute float24 polygon offset, the occlusion queries, the forced readback of the hero and dog texture, and at 1x the direct resolves and the 4x clears. The wait for pipelines and the skip of unchanged uploads were on in every run.
- Occlusion queries at 1x, standing in Brightwood, with an SDK built with its perf counters: about 297 queries a frame were measured with D3D12 and 298 with Vulkan, and 64% of them were hidden with both.
- `rt_pipeline_prewarm`: the second start created 57 pipelines and 44 render targets from the file of the first. It ignores the files of the versions before 0.15.
- `hdr_output`: the frontbuffer is kept in float16 and the picture is the same. Values above 1 need a replaced final pass, which nobody has tried.
- `frame_limit_vblank_sync` and `frame_limit_at_vdswap`: 60.0 fps with a limit of 60 on a 240 Hz display. With the display asleep `WaitForVBlank` returns at once, so the software clock takes over.

Not seen yet: whether the dog fur depth bias stops the flicker in motion (on still pictures the fur looks right with and without it), `vsync` with a limit of the refresh rate, `frame_limit_vblank_offset_ms` on a display that is awake.

Only in the Vulkan driver: color blending as dynamic state and the pipelines prepared for the other alpha test setting, which stop the stutter when an object first fades. Direct3D 12 has no dynamic blend state. Of the 196 pixel shader variants met in a tour of the game with D3D12, the second would have prepared at most 30. The 0.10 fork had neither.

## Not tested

- On Windows: sound, a real pad, the launcher's window and the scripts in `tools` other than the scenario runner and the benchmark.
- `tools/repro/clean_pe.py` trims the exports of `rexruntime.dll` only, so it trims nothing now.
- A release archive, the Guide button, long play and co-op.
