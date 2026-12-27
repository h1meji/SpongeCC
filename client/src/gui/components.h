#pragma once

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <functional>
#include <set>
#include <string>
#include <vector>

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>
#include <imgui/ImGuiRangeSlider.h>

#include "config/settings.h"
#include "gui/gui.h"
#include "util/keys.h"

namespace Sponge::Gui::Components
{
  // Text for one widget, on the stack so drawing doesn't allocate. Longer text gets cut off.
  struct Label
  {
    char text[256];
    const char *c_str() const { return text; }
  };

  inline Label StyleFormat(const char *text)
  {
    Label result;
    snprintf(result.text, sizeof(result.text), "%s", text ? text : "");
    if (Settings::Style::Lowercase)
    {
      for (char *c = result.text; *c; c++)
        *c = (char)std::tolower((unsigned char)*c);
    }
    return result;
  }

  // "##label", an ImGui id without visible text
  inline Label HiddenLabel(const char *label)
  {
    Label result;
    snprintf(result.text, sizeof(result.text), "##%s", label);
    return result;
  }

  inline void DrawMiniGraph(const char *label, std::vector<float> &history, int maxSamples = 100)
  {
    // limit history size
    if (history.size() >= (size_t)maxSamples)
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
    ImGui::TextColored(FloatToImVec4(col), "%s", Components::StyleFormat(text).c_str());
    ImGui::PopFont();
  }

  inline bool CategoryButton(const char *text, float *col = Settings::Style::TextColor, bool selected = false)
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

      ImVec2 cursorPos = ImGui::GetCursorScreenPos();
      ImGui::GetWindowDrawList()->AddLine(
          ImVec2(cursorPos.x, cursorPos.y),
          ImVec2(cursorPos.x, cursorPos.y + 24),
          ImColor(Gui::FloatToImVec4(Settings::Style::AccentColor)),
          2.0f);
      ImGui::Dummy(ImVec2(0, 2)); // advance cursor
    }

    ImGui::PopStyleColor(4);

    return pressed;
  }

  // behaviors
  inline bool CheckboxBehavior(const char *label, bool *v)
  {
    ImGuiWindow *window = ImGui::GetCurrentWindow();
    if (window->SkipItems)
      return false;

    ImGuiContext &g = *GImGui;
    const ImGuiStyle &style = g.Style;
    const ImGuiID id = window->GetID(label);
    const ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);

    const float square_sz = ImGui::GetFrameHeight();
    const ImVec2 pos = window->DC.CursorPos;
    const ImVec2 total_bb_max(pos.x + square_sz + (label_size.x > 0.0f ? style.ItemInnerSpacing.x + label_size.x : 0.0f), pos.y + label_size.y + style.FramePadding.y * 2.0f);
    const ImRect total_bb(pos, total_bb_max);
    ImGui::ItemSize(total_bb, style.FramePadding.y);
    if (!ImGui::ItemAdd(total_bb, id))
    {
      IMGUI_TEST_ENGINE_ITEM_INFO(id, label, g.LastItemData.StatusFlags | ImGuiItemStatusFlags_Checkable | (*v ? ImGuiItemStatusFlags_Checked : 0));
      return false;
    }

    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(total_bb, id, &hovered, &held);
    if (pressed)
    {
      *v = !(*v);
      ImGui::MarkItemEdited(id);
    }

    const ImVec2 check_bb_max(pos.x + square_sz, pos.y + square_sz);
    const ImRect check_bb(pos, check_bb_max);
    ImGui::RenderNavHighlight(total_bb, id);
    ImGui::RenderFrame(check_bb.Min, check_bb.Max, ImGui::GetColorU32((held && hovered) ? ImGuiCol_FrameBgActive : hovered ? ImGuiCol_FrameBgHovered
                                                                                                                           : ImGuiCol_FrameBg),
                       true, style.FrameRounding);
    ImU32 check_col = ImGui::GetColorU32(ImGuiCol_CheckMark);
    bool mixed_value = (g.LastItemData.ItemFlags & ImGuiItemFlags_MixedValue) != 0;
    if (mixed_value)
    {
      // Undocumented tristate/mixed/indeterminate checkbox (#2644)
      // This may seem awkwardly designed because the aim is to make ImGuiItemFlags_MixedValue supported by all widgets (not just checkbox)
      ImVec2 pad(ImMax(1.0f, IM_FLOOR(square_sz / 3.6f)), ImMax(1.0f, IM_FLOOR(square_sz / 3.6f)));
      ImVec2 min_r(check_bb.Min.x + pad.x, check_bb.Min.y + pad.y);
      ImVec2 max_r(check_bb.Max.x - pad.x, check_bb.Max.y - pad.y);
      window->DrawList->AddRectFilled(min_r, max_r, check_col, style.FrameRounding);
    }
    else if (*v)
    {
      const float pad = 2.0f;
      // ImGui::RenderCheckMark(window->DrawList, check_bb.Min + ImVec2(pad, pad), check_col, square_sz - pad * 2.0f);
      window->DrawList->AddRectFilled(ImVec2(check_bb.Min.x + pad, check_bb.Min.y + pad), ImVec2(check_bb.Max.x - pad, check_bb.Max.y - pad), check_col, style.FrameRounding);
    }

    ImVec2 label_pos = ImVec2(check_bb.Max.x + style.ItemInnerSpacing.x, check_bb.Min.y + style.FramePadding.y);
    if (g.LogEnabled)
      ImGui::LogRenderedText(&label_pos, mixed_value ? "[~]" : *v ? "[x]"
                                                                  : "[ ]");
    if (label_size.x > 0.0f)
      ImGui::RenderText(label_pos, label);

    IMGUI_TEST_ENGINE_ITEM_INFO(id, label, g.LastItemData.StatusFlags | ImGuiItemStatusFlags_Checkable | (*v ? ImGuiItemStatusFlags_Checked : 0));
    return pressed;
  }

  inline bool SliderBehaviour(const char *label, ImGuiDataType data_type, void *p_data, const void *p_min, const void *p_max, const char *format, ImGuiSliderFlags flags)
  {
    ImGuiWindow *window = ImGui::GetCurrentWindow();
    if (window->SkipItems)
      return false;

    ImGuiContext &g = *GImGui;
    const ImGuiStyle &style = g.Style;
    const ImGuiID id = window->GetID(label);
    const float w = ImGui::CalcItemWidth();

    const ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);
    const ImRect frame_bb(window->DC.CursorPos, window->DC.CursorPos + ImVec2(w, label_size.y + style.FramePadding.y));
    const ImRect total_bb(frame_bb.Min, frame_bb.Max);

    const bool temp_input_allowed = (flags & ImGuiSliderFlags_NoInput) == 0;
    ImGui::ItemSize(total_bb, style.FramePadding.y);
    if (!ImGui::ItemAdd(total_bb, id, &frame_bb, temp_input_allowed ? ImGuiItemFlags_Inputable : 0))
      return false;

    // Default format string when passing NULL
    if (format == NULL)
      format = ImGui::DataTypeGetInfo(data_type)->PrintFmt;

    const bool hovered = ImGui::ItemHoverable(frame_bb, id, g.LastItemData.ItemFlags);
    bool temp_input_is_active = temp_input_allowed && ImGui::TempInputIsActive(id);
    if (!temp_input_is_active)
    {
      // Tabbing or Ctrl+Click on Slider turns it into an input box
      const bool clicked = hovered && ImGui::IsMouseClicked(0, ImGuiInputFlags_None, id);
      const bool make_active = (clicked || g.NavActivateId == id);
      if (make_active && clicked)
        ImGui::SetKeyOwner(ImGuiKey_MouseLeft, id);
      if (make_active && temp_input_allowed)
        if ((clicked && g.IO.KeyCtrl) || (g.NavActivateId == id && (g.NavActivateFlags & ImGuiActivateFlags_PreferInput)))
          temp_input_is_active = true;

      // Store initial value (not used by main lib but available as a convenience but some mods e.g. to revert)
      if (make_active)
        memcpy(&g.ActiveIdValueOnActivation, p_data, ImGui::DataTypeGetInfo(data_type)->Size);

      if (make_active && !temp_input_is_active)
      {
        ImGui::SetActiveID(id, window);
        ImGui::SetFocusID(id, window);
        ImGui::FocusWindow(window);
        g.ActiveIdUsingNavDirMask |= (1 << ImGuiDir_Left) | (1 << ImGuiDir_Right);
      }
    }

    if (temp_input_is_active)
    {
      // Only clamp Ctrl+Click input when ImGuiSliderFlags_ClampOnInput is set (generally via ImGuiSliderFlags_AlwaysClamp)
      const bool clamp_enabled = (flags & ImGuiSliderFlags_ClampOnInput) != 0;
      return ImGui::TempInputScalar(frame_bb, id, label, data_type, p_data, format, clamp_enabled ? p_min : NULL, clamp_enabled ? p_max : NULL);
    }

    // Draw frame
    const ImU32 frame_col = ImGui::GetColorU32(g.ActiveId == id ? ImGuiCol_FrameBgActive : hovered ? ImGuiCol_FrameBgHovered
                                                                                                   : ImGuiCol_FrameBg);
    ImGui::RenderNavCursor(frame_bb, id);
    ImGui::RenderFrame(frame_bb.Min, frame_bb.Max, frame_col, true, g.Style.FrameRounding);

    // Slider behavior
    ImRect grab_bb;
    const bool value_changed = ImGui::SliderBehavior(frame_bb, id, data_type, p_data, p_min, p_max, format, flags, &grab_bb);
    if (value_changed)
      ImGui::MarkItemEdited(id);

    // Render grab
    ImVec2 modified_grab_bb_min = ImVec2(frame_bb.Min.x + 3, frame_bb.Min.y + 3);
    ImVec2 modified_grab_bb_max = ImVec2(grab_bb.Max.x - 1, grab_bb.Max.y - 1);
    if (grab_bb.Max.x > grab_bb.Min.x)
      window->DrawList->AddRectFilled(modified_grab_bb_min, modified_grab_bb_max, ImGui::GetColorU32(g.ActiveId == id ? ImGuiCol_SliderGrabActive : ImGuiCol_SliderGrab), style.GrabRounding);

    // Display value using user-provided display format so user can add prefix/suffix/decorations to the value.
    char value_buf[64];
    const char *value_buf_end = value_buf + ImGui::DataTypeFormatString(value_buf, IM_ARRAYSIZE(value_buf), data_type, p_data, format);
    if (g.LogEnabled)
      ImGui::LogSetNextTextDecoration("{", "}");
    ImGui::RenderTextClipped(frame_bb.Min, frame_bb.Max, value_buf, value_buf_end, NULL, ImVec2(0.5f, 0.5f));

    // if (label_size.x > 0.0f)
    //   ImGui::RenderText(ImVec2(frame_bb.Max.x + style.ItemInnerSpacing.x, frame_bb.Min.y + style.FramePadding.y), label);

    IMGUI_TEST_ENGINE_ITEM_INFO(id, label, g.LastItemData.StatusFlags | (temp_input_allowed ? ImGuiItemStatusFlags_Inputable : 0));
    return value_changed;
  }

  // MAIN COMPONENTS

  // Right edge (window-local) that row controls align to. Uses the work rect so it respects padding and scrollbars.
  inline float RowRight()
  {
    ImGuiWindow *window = ImGui::GetCurrentWindow();
    return window->WorkRect.Max.x - window->Pos.x - 8.f;
  }

  // Draws a row label and moves the cursor to where a right-aligned control of `width` starts.
  inline void RowLabel(const char *label, float width)
  {
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.f);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2.f);

    ColoredText(label, Settings::Style::TextColor);

    ImGui::SameLine(RowRight() - width);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 2.f);
  }

  // Draws a row label and returns the width left for a control that fills the rest of the row.
  inline float RowLabelFill(const char *label)
  {
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.f);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2.f);

    ColoredText(label, Settings::Style::TextColor);

    ImGui::SameLine();
    float x = ImMax(ImGui::GetCursorPosX() + 12.f, ImGui::GetWindowWidth() * 0.42f);
    ImGui::SetCursorPosX(x);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 2.f);

    return ImMax(60.f, RowRight() - x);
  }

  inline void HorizontalSeperator()
  {
    ImGuiWindow *window = ImGui::GetCurrentWindow();

    ImGui::Dummy(ImVec2(0, 6));
    ImVec2 start = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddLine(
        ImVec2(start.x + 4.f, start.y),
        ImVec2(window->WorkRect.Max.x - 8.f, start.y),
        ImGui::GetColorU32(ImGuiCol_Separator),
        2.f);

    ImGui::Dummy(ImVec2(0, 2));
    ImGui::Dummy(ImVec2(0, 4));
  }

  inline void Description(const char *description)
  {
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.f);
    float col[4] = {0.655f, 0.655f, 0.655f, 1.f};

    ImGui::PushFont(Sponge::Gui::Fonts::JetBrains10);
    ImGui::PushStyleColor(ImGuiCol_Text, FloatToImVec4(col));
    ImGui::PushTextWrapPos(RowRight());
    ImGui::TextUnformatted(StyleFormat(description).c_str());
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
    ImGui::PopFont();
  }

  // Small dimmed heading used above groups of settings.
  inline void SectionTitle(const char *title)
  {
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.f);
    ColoredText(title, Settings::Style::TextColor, Sponge::Gui::Fonts::JetBrains16);
  }

  inline bool SliderInt(const char *label, int *v, int v_min, int v_max, const char *format = "%d", ImGuiSliderFlags flags = 0)
  {
    ImGui::SetNextItemWidth(RowLabelFill(label));

    bool x = SliderBehaviour(HiddenLabel(label).c_str(), ImGuiDataType_S32, v, &v_min, &v_max, format, flags);
    if (ImGui::IsItemHovered())
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    return x;
  }

  inline bool SliderFloat(const char *label, float *v, float v_min, float v_max, const char *format = "%.1f", ImGuiSliderFlags flags = 0)
  {
    ImGui::SetNextItemWidth(RowLabelFill(label));

    bool x = SliderBehaviour(HiddenLabel(label).c_str(), ImGuiDataType_Float, v, &v_min, &v_max, format, flags);
    if (ImGui::IsItemHovered())
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    return x;
  }

  inline bool Checkbox(const char *label, bool *v)
  {
    RowLabel(label, ImGui::GetFrameHeight());

    bool x = CheckboxBehavior(HiddenLabel(label).c_str(), v);
    if (ImGui::IsItemHovered())
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    return x;
  }

  // The range slider draws two value boxes after the track; this is the space they take up.
  inline constexpr float RangeIntInputsWidth = 152.f;
  inline constexpr float RangeFloatInputsWidth = 192.f;

  inline bool RangeFloat(const char *label, float *v1, float *v2, float v_min, float v_max)
  {
    ImGui::SetNextItemWidth(RowLabelFill(label) - RangeFloatInputsWidth);

    return ImGui::RangeSliderFloat(HiddenLabel(label).c_str(), v1, v2, v_min, v_max);
  }

  inline bool RangeInt(const char *label, int *v1, int *v2, int v_min, int v_max)
  {
    ImGui::SetNextItemWidth(RowLabelFill(label) - RangeIntInputsWidth);

    return ImGui::RangeSliderInt(HiddenLabel(label).c_str(), v1, v2, v_min, v_max);
  }

  inline bool TextInput(const char *label, const char *placeholder, char *buf, size_t buf_size, ImGuiInputTextFlags flags = 0)
  {
    ImGui::SetNextItemWidth(RowLabelFill(label));

    bool x = ImGui::InputTextWithHint(HiddenLabel(label).c_str(), placeholder, buf, buf_size, flags);
    if (ImGui::IsItemHovered())
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    return x;
  }

  inline bool Button(const char *label)
  {
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.f);

    bool x = ImGui::Button(StyleFormat(label).c_str(), ImVec2(RowRight() - ImGui::GetCursorPosX(), 0));
    if (ImGui::IsItemHovered())
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    return x;
  }

  inline bool ColorPicker(const char *label, float col[4])
  {
    RowLabel(label, ImGui::GetFrameHeight());

    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
    bool x = ImGui::ColorEdit4(HiddenLabel(label).c_str(), col, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(1);
    if (ImGui::IsItemHovered())
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    return x;
  }

  inline bool DropDown(const char *label, const char *items[], int *item_current, int items_count)
  {
    ImGui::SetNextItemWidth(RowLabelFill(label));

    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.f, 0.f, 0.f, 0.f));
    bool x = ImGui::Combo(HiddenLabel(label).c_str(), item_current, items, items_count);
    ImGui::PopStyleColor();

    if (ImGui::IsItemHovered())
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    return x;
  }

  inline bool KeybindButton(const char *label, int &keybind, bool allowMouse, bool allowKeyboard)
  {
    static Keys::KeyTracker keybindKeys;

    ImVec2 framePadding = ImGui::GetStyle().FramePadding;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(framePadding.x, framePadding.y - 1));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.f, 0.f, 0.f, 0.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.f, 0.f, 0.f, 0.f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.f, 0.f, 0.f, 0.f));

    int keys_size = IM_ARRAYSIZE(Keys::keys);
    static std::set<std::string, std::less<>> bindings;
    auto binding = bindings.find(label);
    bool isBinding = binding != bindings.end();

    Label button;
    snprintf(button.text, sizeof(button.text), "%s##%s", isBinding ? "[...]" : Keys::keys[std::clamp(keybind, 0, keys_size - 1)], label);

    if (isBinding)
    {
      ImGui::Button(button.c_str(), ImVec2(120, 0));

      for (int i = 0; i < keys_size; i++)
      {
        if (!keybindKeys.IsPressed(i) || (!allowMouse && Keys::IsMouseButton(i)) || (!allowKeyboard && Keys::IsKeyboardKey(i)))
          continue;

        if (i == VK_ESCAPE)
          keybind = 0;
        else
          keybind = i;

        bindings.erase(binding);
        Gui::IsBindingKey = false;
        break;
      }
    }
    else
    {
      if (ImGui::Button(button.c_str(), ImVec2(120, 0)))
      {
        bindings.insert(label);
        Gui::IsBindingKey = true;
      }
    }

    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar();

    return true;
  }
}