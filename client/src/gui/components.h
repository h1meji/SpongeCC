#pragma once

#include <vector>

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>

#include "config/settings.h"
#include "gui/gui.h"

namespace Sponge::Gui::Components
{
  inline std::string StyleFormat(const char *text)
  {
    if (!text)
      return "";

    std::string result(text);
    if (Settings::Style::lowercase)
    {
      std::transform(result.begin(), result.end(), result.begin(),
                     [](unsigned char c)
                     { return std::tolower(c); });
    }
    return result;
  }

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

  inline void VerticalSeperator()
  {
    ImVec2 windowPos = ImGui::GetWindowPos();
    ImVec2 windowSize = ImGui::GetWindowSize();

    ImVec2 cursorPos = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddLine(
        ImVec2(cursorPos.x, windowPos.y + 7),
        ImVec2(cursorPos.x, windowPos.y + windowSize.y - 8),
        ImGui::GetColorU32(ImGuiCol_Separator),
        2.0f);

    ImGui::Dummy(ImVec2(2, 0)); // advance cursor
  }

  inline void ColoredText(const char *text, float *col, ImFont *font = Fonts::JetBrains14)
  {
    ImGui::PushFont(font);
    ImGui::TextColored(FloatToImVec4(col), Components::StyleFormat(text).c_str());
    ImGui::PopFont();
  }

  inline bool CategoryButton(const char *text, float *col = Settings::Style::text_color, bool selected = false)
  {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.f, 0.f, 0.f, 0.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.f, 0.f, 0.f, 0.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.f, 0.f, 0.f, 0.f));
    ImGui::PushStyleColor(ImGuiCol_Text, Gui::FloatToImVec4(col));

    bool pressed = false;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10.f);

    ImGui::Button(text);

    if (ImGui::IsItemHovered())
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    if (ImGui::IsItemClicked())
      pressed = true;

    if (selected)
    {
      ImGui::SameLine(98);

      ImVec2 windowPos = ImGui::GetWindowPos();
      ImVec2 windowSize = ImGui::GetWindowSize();

      ImVec2 cursorPos = ImGui::GetCursorScreenPos();
      ImGui::GetWindowDrawList()->AddLine(
          ImVec2(cursorPos.x, cursorPos.y),
          ImVec2(cursorPos.x, cursorPos.y + 24),
          ImColor(Gui::FloatToImVec4(Settings::Style::accent_color)),
          2.0f);
      ImGui::Dummy(ImVec2(0, 2)); // advance cursor
    }

    ImGui::PopStyleColor(4);

    return pressed;
  }
}