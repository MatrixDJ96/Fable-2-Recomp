// Benchmark in the main menu and the launcher (--fable2.benchmark): plays the session of
// tools/scenarios/benchmark.txt once on the newest save, with saving blocked, and returns to the
// main menu, where benchmark_dialog.h shows the results until they are closed. See
// docs/feature/benchmark/.
//
// Include after fable2_console.h, which runs the session's commands.

#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <future>
#include <mutex>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <rex/logging/log_category.h>

#include "coop_gate.h"          // when the game last quit to the front end
#include "benchmark_session.h"  // kSession, made from tools/scenarios/benchmark.txt (CMakeLists.txt)

namespace fable2::benchmark {

struct Part {
  std::string name;            // as in the session, e.g. "film-slums"
  bool load = false;           // a load has seconds only
  double seconds = 0.0;
  std::vector<float> frame_ms;
};

// The numbers of a played part, by the rules of the FPS meter (src/diagnostics/fps_meter.h).
struct Numbers {
  double fps = 0.0, low = 0.0, worst_ms = 0.0;
  size_t hitches = 0;
};
inline Numbers Summarize(std::vector<float> frame_ms) {
  Numbers n;
  if (frame_ms.empty()) return n;
  double total = 0.0;
  for (const float ms : frame_ms) {
    total += ms;
    n.hitches += ms > 50.0f;
  }
  std::sort(frame_ms.begin(), frame_ms.end());
  const float p99 = frame_ms[std::min(frame_ms.size() - 1, frame_ms.size() * 99 / 100)];
  n.fps = total > 0.0 ? 1000.0 * frame_ms.size() / total : 0.0;
  n.low = p99 > 0.0f ? 1000.0 / p99 : 0.0;
  n.worst_ms = frame_ms.back();
  return n;
}

struct State {
  std::atomic<bool> running{false};      // from the start until the world is gone again: no saving
  std::atomic<bool> leaving{false};      // the session has ended, the world is on its way out
  std::atomic<bool> stuck{false};        // the quit got no answer: neither picture nor results wait for it
  std::atomic<int64_t> world_ms{0};      // the last update of the world
  std::atomic<int64_t> started_ms{0};
  std::atomic<bool> hero_hidden{false};  // the session's own fade has taken over from Curtain()
  std::atomic<bool> stopping{false};     // the window closes
  std::atomic<bool> recording{false};    // OnFrame keeps the frame times
  std::atomic<bool> show_results{false};
  std::atomic<bool> no_save{false};      // nothing was played: there is no save to play it on
  std::mutex mutex;                      // guards the fields below
  std::vector<float> frame_ms;
  std::vector<Part> parts;
  std::string error;                     // the failing reply, empty when all went well
  std::future<void> task;
};
inline State& S() {
  static State state;
  return state;
}

// While the picture stays black: from the end of the save's load until the session fades it out
// itself (its first command runs a moment after the world does, with the hero already in the
// picture), and from the session's end until the world is gone.
inline bool Curtain() {
  const State& s = S();
  return s.running.load() && !s.stuck.load() &&
         (s.leaving.load() || (!s.hero_hidden.load() &&
                               uievents::LastFired("FINISHED_TRANSITIONING_TO_GAME") > s.started_ms.load()));
}

// Once per main loop, on the game thread.
inline void OnFrame() {
  static std::chrono::steady_clock::time_point last;
  const auto now = std::chrono::steady_clock::now();
  State& s = S();
  if (s.recording.load(std::memory_order_relaxed)) {
    std::lock_guard lock(s.mutex);
    s.frame_ms.push_back(std::chrono::duration<float, std::milli>(now - last).count());
  }
  last = now;
  // The results wait for the world to stop, so nothing plays on behind them. A load stops it too:
  // saving stays blocked until the game has quit to the front end.
  if (s.leaving.load(std::memory_order_relaxed) && coop::LeftGameplayMs() > s.started_ms.load() &&
      uievents::NowMs() - s.world_ms.load() > 1000) {
    if (!s.stuck.load()) s.show_results.store(true);
    s.leaving.store(false);
    s.running.store(false);
  }
}

// Before every update of the world, on its thread.
inline void OnWorldUpdate() { S().world_ms.store(uievents::NowMs(), std::memory_order_relaxed); }

// The pad's buttons, on the thread that reads them. True while the game gets no input: during the
// session, where a quit by hand would leave a Lua command waiting for the next save, and behind
// the results, which A or B closes.
inline bool OnPadRead(uint16_t buttons) {
  static uint16_t previous = 0;
  const uint16_t pressed = buttons & static_cast<uint16_t>(~previous);
  previous = buttons;
  State& s = S();
  if (!s.show_results.load()) return Curtain() || (s.running.load() && s.hero_hidden.load() && !s.stuck.load());
  if (pressed & 0x3000) s.show_results.store(false);
  return true;
}

inline constexpr std::chrono::seconds kStepTimeout{300};  // longer than `boot` waits for a load

// Runs console lines until they are done. False on a failing reply, which it keeps for the results.
inline bool RunLines(const std::string& lines) {
  State& s = S();
  const auto result = console::run_remote(lines, kStepTimeout, [&] { return !s.stopping.load(); });
  std::string error = result.finished ? "" : "no answer from: " + lines.substr(0, 60);
  for (const std::string& line : result.lines) {
    if (console::replies::IsFailingLine(line)) {
      error = line;
      break;
    }
  }
  if (error.empty()) return true;
  REXSYS_ERROR("[benchmark] {}", error);
  std::lock_guard lock(s.mutex);
  if (s.error.empty()) s.error = error;
  return false;
}

// Plays the session after its first part, the load of the save, which the main menu did.
inline bool PlaySession() {
  static const std::string kBegin = "echo __bench begin ", kEnd = "echo __bench end";
  State& s = S();
  std::istringstream session(kSession);
  std::string line, lines;
  while (std::getline(session, line) && line != kEnd) {
  }
  Part part;
  std::chrono::steady_clock::time_point begin;
  auto finish_part = [&] {
    part.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
    s.recording.store(false);
    std::lock_guard lock(s.mutex);
    part.frame_ms = std::exchange(s.frame_ms, {});
    s.parts.push_back(std::exchange(part, {}));
  };
  while (std::getline(session, line)) {
    if (line.starts_with(kBegin)) {
      if (!RunLines(std::exchange(lines, {}))) return false;
      s.hero_hidden.store(true);
      std::istringstream words(line.substr(kBegin.size()));
      std::string kind;
      words >> kind >> part.name;
      part.load = kind == "load";
      begin = std::chrono::steady_clock::now();
      s.recording.store(!part.load);
    } else if (line == kEnd) {
      if (!RunLines(std::exchange(lines, {}))) return false;
      finish_part();
    } else {
      lines += line + "\n";
    }
  }
  return RunLines(lines);
}

// `load`: the command that loads the save, empty when the main menu is doing it.
inline void Run(std::string load) {
  State& s = S();
  // The console holds the queue until the save is in play (console State::BootJob).
  const bool in_play = RunLines(load + "\nlevel");
  if (in_play) PlaySession();
  s.recording.store(false);
  if (!in_play) {
    s.show_results.store(true);
    s.running.store(false);
    return;
  }
  s.leaving.store(true);
  // What outlives the save is put back: the HUD, the clock and the camera's wrapper.
  if (RunLines(
          "stoptime off\n"
          "lua if __bench then SACCamera.ClearTime = __bench.clear end; Debug.SetDrawGUI(true); Debug.QuitToFrontEnd()"))
    return;
  // The world may never stop, which the results would wait for behind a black picture.
  s.stuck.store(true);
  s.show_results.store(true);
}

inline void Start(const char* load) {
  State& s = S();
  if (s.running.exchange(true)) return;
  if (s.task.valid()) s.task.wait();
  s.show_results.store(false);
  s.leaving.store(false);
  s.stuck.store(false);
  s.no_save.store(false);
  s.hero_hidden.store(false);
  s.started_ms.store(uievents::NowMs());
  {
    std::lock_guard lock(s.mutex);
    s.parts.clear();
    s.frame_ms.clear();
    s.error.clear();
  }
  s.task = std::async(std::launch::async, Run, std::string(load));
}

// Without a save the results screen says so.
inline bool HasSave(const std::filesystem::path& saves) {
  std::error_code ec;
  for (std::filesystem::recursive_directory_iterator file(saves, ec), end; !ec && file != end; file.increment(ec)) {
    if (file->path().filename() == "mainsave.bin") return true;
  }
  S().no_save.store(true);
  S().show_results.store(true);
  return false;
}

// The menu item, on the game thread. True when the caller is to open Load Game.
inline bool StartFromMenu(const std::filesystem::path& saves) {
  if (S().running.load() || !HasSave(saves)) return false;
  console::BootFromLoadGame();
  Start("");
  return true;
}

// --fable2.benchmark: goes through the title and the main menu by itself.
// Not without a save: `boot` would choose what stands in Load Game's place.
inline void StartFromLauncher(const std::filesystem::path& saves) {
  if (HasSave(saves)) Start("boot");
}

inline void Stop() {
  S().stopping.store(true);
  if (S().task.valid()) S().task.wait();
}

}  // namespace fable2::benchmark

extern "C" void __imp__SaveManager_CanSave_824EBF30(PPCContext& ctx, uint8_t* base);
// Every save asks this first (SaveManager_Save_824E8990 in fable_2_manifest.toml).
extern "C" void SaveManager_CanSave_824EBF30(PPCContext& ctx, uint8_t* base) {
  if (fable2::benchmark::S().running.load()) {
    ctx.r3.u64 = 0;
    return;
  }
  __imp__SaveManager_CanSave_824EBF30(ctx, base);
}

extern "C" void Clock_GetSeconds_8221EB78(PPCContext& ctx, uint8_t* base);
extern "C" void __imp__TitleScreen_Update_826C63D8(PPCContext& ctx, uint8_t* base);
// After 30 s without a button the title screen plays the game's demo video, fights and all:
// not behind the results.
extern "C" void TitleScreen_Update_826C63D8(PPCContext& ctx, uint8_t* base) {
  if (fable2::benchmark::S().show_results.load()) {
    const PPCContext saved = ctx;
    Clock_GetSeconds_8221EB78(ctx, base);
    const uint64_t now = ctx.f1.u64;
    ctx = saved;
    REX_STORE_U64(ctx.r3.u32 + 64, now);
  }
  __imp__TitleScreen_Update_826C63D8(ctx, base);
}
