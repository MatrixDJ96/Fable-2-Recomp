# Benchmark: technical notes

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## Goal

Speed numbers that repeat from run to run and cover more than a hero standing still: loads, films through towns and open country, and battles, pleasant enough to watch two versions side by side. They have to come from an unmodified release too, so a build can be compared with it.

## Design

### Use

`python tools/run_benchmark.py --game <folder of fable_2> --root <folder with default.xex, data and console>`

`--runs` sets the counted runs (default 2). Arguments after `--` go to the game, for example `-- --frame_limit=0`. Everything else is in the file's header.

### How it works

| Piece | What it does |
| --- | --- |
| `tools/scenarios/benchmark.txt` | The session, as console commands. `__bench begin <kind> <name>` and `__bench end` mark the parts |
| `tools/run_benchmark.py` | Starts the game with `FABLE2_FPS_METER=1`, hands it the scenario as `tools/run_scenario.py` does, follows `console/out.txt` and `fps_meter.log`, closes the game and prints the table |
| `RECOMPLAUNCHER_DATA` | Points the game at a temporary copy of the saves, settings and caches. The saves are copied again for each run, and only the newest is kept: with a single save, Load Game loads it without a list |
| `src/menu/benchmark.h` | The main menu's and the launcher's Benchmark: plays the same scenario, which `CMakeLists.txt` puts into the program, on a thread that hands its parts to the console with `run_remote` |
| `src/menu/benchmark_dialog.h` | The results, on a full screen until A or B; the loads in a block of their own |

The tool gives a played part the five-second windows of the FPS meter that lie wholly inside it. Its 1% low is the mean of the windows' values. The game's own benchmark keeps every frame time of the part and takes the 1% low over all of them, so its number can differ a little.

What the scenario uses of the game (**Verified**, all seen working in the game):

- `SACCamera.ClearTime`, the last call of every update of the gameplay camera (`src/lua/mouse_diag.lua`): wrapped to place the camera with `Camera.MoveToCut` and `Camera.SetTargetCut`. The game's free camera can't be used: once `Debug.SetUseFreeCamera(true)` ran after `Player.StartScriptControlMode`, no Lua command was answered any more.
- **A film** is a list of camera keys, one per second: position, yaw and pitch, the control points of a uniform cubic B-spline. So speed and turning change without a jump. The keys were computed outside the game from a map of the ground the hero can walk on, filled from `Navigation.AIMeshRayCastHasCollided` and `Navigation.GetBestHeightFor` in steps of 2 m. The path keeps away from walls and trunks, the speed grows with the room around it (up to about 8 m/s) and falls before a bend, and the camera turns by about 28 degrees a second at most. The camera is placed about 15 times a second, and the recomp's interpolation draws the frames between.
- **Fades** are `GUI.FadeScreenOut` and `GUI.FadeScreenIn`. A load brings the picture and the hero back by itself, so until a scene starts every camera update makes the screen black and hides the hero, the dog and the golden trail (`Breadcrumber.SetAsActive`) again.
- `Debug.SetDrawGUI(false)` hides the HUD before the loads. Hidden during the first ten seconds after a load, the region's name stays on the screen for good. `GraphicAppearance.SetAsDrawable(entity, false)` hides the hero and the dog.
- After `Debug.LoadLevel` the next Lua command is answered when the world runs again, which ends a load.
- **A battle:** `Debug.CreateEntityAt` makes the creatures, `Faction.AddTemporaryEntityRelationship` makes the two sides enemies and leaves the hero out, `CombatRegister:SetScriptTarget` gives each one its first opponent. From there on the game's own AI fights. `Health.SetCantDie` keeps them all standing until the part has ended. The hero stands hidden 15 m or more away, and `Combat.SetCanBeAttacked` keeps him out of it. Garth, Reaver and Hammer can be made in the same way, but outside their quests they don't fight back.

### In the game

- `FrontMenu_Populate` adds the item above Quit (`src/menu/menu_items.h`). When it is chosen, the event is handed on with the name of the game's own "Load Game" item, and the console's `boot` picks the newest save if a list opens.
- The launcher starts the game with `--fable2.benchmark=true`. Then `boot` goes through the title and the main menu to the newest save. Without a save nothing is started from either place, and the results screen says why.
- From the end of the save's load to the session's first command the world runs for a moment with the hero in it. A black picture covers that (`Curtain`).
- `SaveManager_CanSave_824EBF30`, which every save asks first, answers no from the start until the game has quit to the front end (`LeftGameplayMs` in `src/input/coop_gate.h`) and the world has stood still for a second. When the quit gets no answer, as during a load of more than 30 s, the results come at once and saving stays blocked until then.
- At the end, or when a step fails, it shows the HUD again, starts the clock, takes its camera wrapper out and calls `Debug.QuitToFrontEnd`. The picture is black until the world has not been updated for a second, so nothing fights on behind the results. Then they cover the screen until they are closed, and the title screen behind them gets no input. Left alone for 30 seconds that screen would play the game's demo video, with its fights; `TitleScreen_Update_826C63D8` has its timer renewed while the results show. A failed step is named under the results.

### Loads can stand still in steps of five seconds

The FPS meter showed single frames of 5.1 and 15.1 seconds during some loads, in 1.7.0 and on 0.15; the runs under Verification had none. During such a frame the main loop waits in `ProcessGameFrame_82276C30` for the 3D engine's thread, which waits for a request to finish (stacks taken during a stall). **Inference** from the even steps: a timer of the game ends the wait. Which one is not known. The SDK's `faster_loading` (off by default, experimental) runs the guest's clock faster in such moments. The table gives a load as its fastest and slowest run for this reason.

## What changed

- `tools/scenarios/benchmark.txt`, `tools/run_benchmark.py`, `src/menu/benchmark.h`, `src/menu/benchmark_dialog.h` (new).
- `src/menu/main_menu.cpp`, `src/menu/menu_items.h`: the main menu's item. `src/core/fable_2_app.h`: `--fable2.benchmark`, the results and the close of the window. `CMakeLists.txt`: the scenario in the program.
- `launcher/Fable2.Launcher/MainWindow.axaml`, `MainWindow.axaml.cs`, `locales.txt`: the launcher's Benchmark button.
- Named: `TitleScreen_Update_826C63D8` (was `ProcessAndProcessAndProcess1723_826C63D8`), `Clock_GetSeconds_8221EB78` (was `ProcessAndProcessAndProcess1100_8221EB78`).
- `tests/tools/test_run_benchmark.py` (new).

## Verification

Intel i7-14700K, RTX 5070 Ti, Linux, Vulkan, 4K at 3x, GOTY Italy, same save and settings, in a hidden window. Average of two counted runs, frame rate with the 1% low in brackets:

| Part | Official 1.7.0 | SDK 0.15 | Difference |
| --- | --- | --- | --- |
| film-bowerstone | 75.9 (57.1) | 87.5 (63.4) | +15% |
| film-slums | 82.5 (65.5) | 90.6 (71.4) | +10% |
| film-bloodstone | 84.0 (65.1) | 91.2 (71.2) | +9% |
| film-bowerlake | 75.4 (65.7) | 78.7 (69.0) | +4% |
| battle-bowerlake | 68.0 (58.2) | 74.7 (65.2) | +10% |
| film-brightwood | 72.4 (62.7) | 74.7 (65.2) | +3% |
| battle-brightwood | 68.3 (58.5) | 72.3 (62.0) | +6% |
| film-wraithmarsh | 90.3 (73.3) | 90.4 (73.3) | 0% |
| battle-wraithmarsh | 64.1 (50.7) | 69.7 (52.6) | +9% |

The two runs differ by 2.6% at most, except for battle-wraithmarsh on 1.7.0 (5.1%).

Loads in seconds, fastest to slowest of the same two runs. None of them stood still:

| Load | Official 1.7.0 | SDK 0.15 |
| --- | --- | --- |
| save | 5.5 to 6.0 | 4.6 to 4.7 |
| bowerstone | 3.5 to 3.6 | 2.9 |
| slums | 3.2 to 3.4 | 2.4 to 2.5 |
| bloodstone | 3.2 to 3.5 | 2.7 to 2.8 |
| bowerlake | 3.2 | 2.7 to 2.8 |
| brightwood | 3.4 | 2.7 to 2.8 |
| wraithmarsh | 3.5 to 3.6 | 3.0 |

Frames longer than 50 ms inside the films and battles, and the longest of them. Both builds started with an empty NVIDIA shader cache, so the first run shows the stutter of a first visit:

| Run | Official 1.7.0 | SDK 0.15 |
| --- | --- | --- |
| first, not counted | 33, 690 ms | 4, 523 ms |
| second | 1, 185 ms | 0 |
| third | 1, 242 ms | 0 |

The pipeline lists the two builds started from were not the same: a file of 25 KB for 1.7.0 and of 38 KB for 0.15, each from the build's own earlier sessions. So the first row is not a like for like comparison.

On Windows 11 (RTX 5070 Ti, GOTY Italy), with D3D12 and with Vulkan, on a copy of the saves:

- `tools/run_benchmark.py` at 4K and 3x, on 1.7.0 and on this build.
- Benchmark in the main menu at 1x, to its end: no reply was a failure, the game went back to the title screen by itself, the demo video didn't start in the six minutes after it, and no file of the saves had changed.
- `--fable2.benchmark` at 1x with a step made to fail (`lua __bench.shoot = nil` through the console): the session ended there, the log named the reply, the game went back to the title screen and closed cleanly, and no file of the saves had changed. Start pressed and photo mode asked for in a film did nothing.

## Not tested

- A click on the launcher's button on Windows. What it starts, `--fable2.benchmark`, has run there.
- Another save, game version or language. The films and battles have fixed places in each region, so the save's place shouldn't matter (Inference).
- Several saves, where Load Game opens a list, and none at all.
- More than two counted runs. The people in the towns walk where they like and the creatures fight as they like, so the battles can vary more than the films.
