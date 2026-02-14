#pragma once

#include <vector>

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>

namespace Sponge::Gui::Components
{
  inline void DrawMiniGraph(const char *label, std::vector<float> &history, int maxSamples = 100)
  {
    // limit history size
    if (history.size() >= maxSamples)
      history.erase(history.begin());

    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));

    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 2);
    ImGui::PlotLines(
        label,
        history.data(),
        history.size(),
        0,
        nullptr,
        FLT_MAX, FLT_MAX,
        ImVec2(40, 18));

    ImGui::PopStyleColor(1);
  }
}