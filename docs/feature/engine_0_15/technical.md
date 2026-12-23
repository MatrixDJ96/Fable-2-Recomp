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

**Manifest.** A function entry inside the body of another function splits that function in 0.15. The 186 entries that did this, all from the function-pointer scan, are gone from `fable_2_manifest.toml`. `0x82BE9F3C` is new: a branch lands on it and it belongs to no function.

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

## What changed

- `thirdparty/rexglue-sdk`: the merge of 0.15.0 and the fork's features on top of it.
- `src/core/fable2_settings.h`, `src/core/fable2_engine_settings.h` and `src/input/input_driver.h` (new); the hooks, the overrides and the launcher follow the new SDK.
- `generated/rexglue.cmake` is gone, the SDK package brings its own.
- Gone, because 0.15 has what they did: `src/vulkan_smoke.cpp`, `tools/build_sdk_vulkan.cmd`, `tools/setup_sdk_src.cmd`, `tools/vulkan_sdk/`, `thirdparty/rexglue-sdk-local.patch`, `thirdparty/rexglue-sdk-submodule-pins.txt`, and the Vulkan headers of the smoke test in `thirdparty/vulkan/` and `thirdparty/vk_video/`.

## Verification

On Linux (Vulkan, GOTY Italy, 4K at 3x):

- `python -m pytest` passes, except `test_should_leave_no_appdir_behside_the_release`, which depends on the order the file system lists files in. The native tests of the 0.10 fork's own classes (clocked audio sink, frame limiter, present rate limiter, guest frame meter) are gone with those classes.
- All ten files in `tools/scenarios`, and a clean exit. Closing the game while the render thread waits for the GPU needed a stop check in the frame limiter override (`StopPoint` in `hotfunc_yield.h`).
- Speed at the start of a save with `FABLE2_FPS_METER=1`: 80 fps, 1% lows of 62 to 66.

On Windows 11 (GOTY Italy, 4K at 3x, RTX 5070 Ti):

- `build.cmd package`, `python -m pytest`, the launcher tests and `tests/run_native_tests.cmd` pass.
- With D3D12 and with Vulkan: start, loading a save, travel to Brightwood and Bowerstone, screenshots, and a clean exit.

The same as on 0.10: the left part of the HUD is cut off at 4:3; the dog is black with `realtime_texture_morphing` off; closing the window on a Hardcore+ hero saves, but the window stays open until it is closed again.

### Windows only and still open

The project's additions to the D3D12 driver of the old SDK are ported to 0.15. They have run in the game on Windows 11 with an RTX 5070 Ti, at 3x and at 1x with MSAA, most of them on a scene held still in photo mode, switched on and off with `cvar`:

- Seen to work, and to look the same as with Vulkan: screenshots (`shot`), the photo mode color grade (Sepia), the shader constant overrides (a 12 times wider shadow filter).
- Ran with the same picture on and off, and no error in the log: CPU terrain and skinning, the GPU sync at the start of a frame, the absolute float24 polygon offset, the occlusion queries, the forced readback of the hero and dog texture, and at 1x the direct resolves and the 4x clears. The wait for pipelines and the skip of unchanged uploads were on in every run.
- Occlusion queries at 1x, standing in Brightwood, with an SDK built with its perf counters: about 297 queries a frame were measured with D3D12 and 298 with Vulkan, and 64% of them were hidden with both.
- `rt_pipeline_prewarm`: the second start created 57 pipelines and 44 render targets from the file of the first. It ignores the files of the versions before 0.15.
- `hdr_output`: the frontbuffer is kept in float16 and the picture is the same. Values above 1 need a replaced final pass, which nobody has tried.
- `frame_limit_vblank_sync` and `frame_limit_at_vdswap`: 60.0 fps with a limit of 60 on a 240 Hz display. With the display asleep `WaitForVBlank` returns at once, so the software clock takes over.

Not seen yet: whether the dog fur depth bias stops the flicker in motion (on still pictures the fur looks right with and without it), `vsync` with a limit of the refresh rate, `frame_limit_vblank_offset_ms` on a display that is awake.

## Not tested

- On Windows: sound, a real pad, the launcher's window and the scripts in `tools` other than the scenario runner.
- `tools/repro/clean_pe.py` trims the exports of `rexruntime.dll` only, so it trims nothing now.
- A release archive, the Guide button, long play and co-op.
