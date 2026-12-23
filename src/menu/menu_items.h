// Menu items the recomp adds to the game's own menus.

#pragma once

#include <functional>
#include <string_view>

namespace fable2::menu {

struct MenuItem {
  // Unique item name the game passes back when the item is chosen.
  std::string_view id;
  // Key into locales.txt (namespaced Game_<ID>), resolved per build against
  // the guest's active locale: requested -> en -> raw id.
  std::string_view label;
  bool (*activate)();
  // The game's own item to choose when `activate` returns true, or empty.
  std::string_view then = {};
};

// Called on the game thread; the app closes the window from the UI thread.
void SetQuitHandler(std::function<void()> handler);
bool QuitGame();

// Starts the benchmark (src/menu/benchmark.h) and opens the game's Load Game. Called on the
// game thread.
void SetBenchmarkHandler(std::function<bool()> handler);
bool StartBenchmark();

inline constexpr MenuItem kMainMenuItems[] = {
    {"RecompBenchmark", "Game_BenchmarkMenuItem", StartBenchmark, "Load Game"},
    {"RecompQuit", "Game_QuitMenuItem", QuitGame},
};

}  // namespace fable2::menu
