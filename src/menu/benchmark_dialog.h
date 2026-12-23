// The results of the main menu's Benchmark (src/menu/benchmark.h), drawn on the UI thread
// over the game with its own typeface, like the difficulty cards (src/core/difficulty_dialog.h).

#pragma once

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include <imgui.h>
#include <rex/ui/ui_system.h>

#include "benchmark.h"
#include "game_locales.h"
#include "photo_mode_font.h"

namespace fable2::benchmark {

class ResultsDialog final : public rex::ui::DialogBase {
 protected:
  // Only while there may be something to show, so that the window does not keep repainting.
  bool NeedsContinuousPaint() const override { return S().running.load() || S().show_results.load(); }

  // Always true: false would remove the dialog for good.
  bool Draw(ImGuiIO& io) override {
    if (!S().show_results.load()) {
      rows_.clear();
      if (Curtain()) ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(0, 0), io.DisplaySize, IM_COL32(0, 0, 0, 255));
      return true;
    }
    if (rows_.empty()) ReadResults();

    const ImVec2 size = io.DisplaySize;
    unit_ = std::max(0.2f, std::min(size.y / 720.0f, size.x / 1000.0f));
    list_ = ImGui::GetForegroundDrawList();
    list_->AddRectFilled(ImVec2(0, 0), size, IM_COL32(12, 9, 5, 255));

    const float left = size.x * 0.5f - 440.0f * unit_;
    float y = size.y * 0.5f - (rows_.size() * 0.5f + 1.5f) * kLine * unit_;
    Text(left, y, kGold, Tr("Game_Benchmark_Title"));
    y += 1.4f * kLine * unit_;
    for (const Row& row : rows_) {
      for (size_t i = 0; i < row.size(); ++i) {
        const ImU32 color = row[0].empty() || row.size() == 1 ? kDim : kCream;
        if (i == 0) {
          Text(left, y, color, row[i]);
        } else {
          const float right = left + (340.0f + 135.0f * i) * unit_;
          Text(right - gamefont::Measure(row[i].c_str(), kText * unit_, kText), y, color, row[i]);
        }
      }
      y += kLine * unit_;
    }
    Text(left, y + 0.6f * kLine * unit_, kDim, Tr("Game_Benchmark_Close"));
    return true;
  }

 private:
  using Row = std::vector<std::string>;

  // 720p units, like the difficulty cards.
  static constexpr float kText = 24.0f;
  static constexpr float kLine = 32.0f;
  static constexpr ImU32 kCream = IM_COL32(240, 230, 204, 255);
  static constexpr ImU32 kDim = IM_COL32(196, 184, 156, 255);
  static constexpr ImU32 kGold = IM_COL32(218, 182, 98, 255);

  std::vector<Row> rows_;
  ImDrawList* list_ = nullptr;
  float unit_ = 1.0f;

  static std::string Tr(const std::string& id) {
    return fable2::menu::ResolveGameTextNarrow(id, fable2::menu::LastGuestLocale());
  }

  void Text(float x, float y, ImU32 color, const std::string& text) {
    gamefont::Draw(list_, ImVec2(x, y), kText * unit_, kText, color, text.c_str());
  }

  void ReadResults() {
    if (S().no_save.load()) {
      rows_.push_back({Tr("Game_Benchmark_NoSave")});
      return;
    }
    rows_.push_back({"", Tr("Game_Benchmark_Fps"), Tr("Game_Benchmark_Low"), Tr("Game_Benchmark_Worst"),
                     Tr("Game_Benchmark_Hitches")});
    auto number = [](const char* format, double value) {
      char text[32];
      std::snprintf(text, sizeof(text), format, value);
      return std::string(text);
    };
    std::vector<Row> loads{{" "}, {Tr("Game_Benchmark_Loads")}};
    std::lock_guard lock(S().mutex);
    for (const Part& part : S().parts) {
      std::string id = "Game_Benchmark_Part_" + part.name;
      std::replace(id.begin(), id.end(), '-', '_');
      if (part.load) {
        loads.push_back({Tr(id), number("%.1f s", part.seconds)});
        continue;
      }
      const Numbers n = Summarize(part.frame_ms);
      rows_.push_back({Tr(id), number("%.1f", n.fps), number("%.1f", n.low), number("%.0f ms", n.worst_ms),
                       number("%.0f", double(n.hitches))});
    }
    rows_.insert(rows_.end(), loads.begin(), loads.end());
    if (!S().error.empty())
      rows_.push_back({fable2::menu::FormatGameText(Tr("Game_Benchmark_Failed"), {S().error})});
  }
};

}  // namespace fable2::benchmark
