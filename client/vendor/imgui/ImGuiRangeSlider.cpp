#include "ImGuiRangeSlider.h"
#include <sstream>
#include <string>
#include <algorithm>

namespace ImGui
{

  static float bar_width = 5;

  template <typename T>
  void clip(T &n, const T &lower, const T &upper)
  {
    n = (std::max)(lower, (std::min)(n, upper));
  }

  template <class t>
  bool drawGrabber(const char *id, ImVec2 &pos, t &input, const t &min, const t &max, float width, float height, int idnum)
  {
    ImGuiWindow *win = GetCurrentWindow();
    const ImU32 inactive_color = ColorConvertFloat4ToU32({0.f, 0.f, 0.f, 0.f});
    const ImU32 active_color   = ColorConvertFloat4ToU32({0.f, 0.f, 0.f, 0.f});

    float scale = max / width;
    bool changed = false;
    bool hovered = false;
    int current_draw_bar = (int)(input / scale);

    SetCursorScreenPos({pos.x + current_draw_bar, pos.y});
    std::string nid = id + std::to_string(idnum);
    PushID(nid.c_str());
    ImGui::InvisibleButton(nid.c_str(), {bar_width, height});
    if (IsItemActive() || IsItemHovered())
    {
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    if (IsItemActive() && IsMouseDragging(0))
    {
      input += (GetIO().MousePos.x - (pos.x + current_draw_bar)) * scale;
      clip(input, min, max);
      changed = hovered = true;
    }
    win->DrawList->AddRectFilled(
      {pos.x + current_draw_bar, pos.y},
      {pos.x + current_draw_bar + bar_width, pos.y + height},
      (IsItemActive() || IsItemHovered() || hovered) ? active_color : inactive_color
    );
    PopID();
    return changed;
  }

  template <class t>
  bool RangeSlider(const char *id, const t &min, const t &max, t &low, t &high)
  {
    ImGuiWindow *win = GetCurrentWindow();
    ImGuiContext &g     = *GImGui;
    ImGuiStyle   &style = g.Style;
    const float button_size = GetFrameHeight();
    float width  = (CalcItemWidth() - (button_size + style.ItemInnerSpacing.x) * 2) + 116;
    float height = ImGui::GetTextLineHeightWithSpacing();
    bool changed = false;

    SetNextItemWidth(ImMax(1.0f, width));
    ImVec2 pos = win->DC.CursorPos;
    ImVec2 end = {pos.x + width, pos.y + height};

    float scale = (float)max / width;  // value-units per pixel

    // Background track
    win->DrawList->AddRectFilled(
      pos, end,
      ColorConvertFloat4ToU32(GImGui->Style.Colors[ImGuiCol_FrameBg]),
      GImGui->Style.FrameRounding
    );

    // Pixel positions of the two grabbers (no padding)
    float low_px  = (float)low  / scale;
    float high_px = (float)high / scale;

    // Uniform padding between the frame track and the filled bar.
    // fill_left/fill_right are used by both the draw call and all hit-tests,
    // so the visual and interaction regions are always in sync.
    const float fill_pad = 3.0f;
    float fill_left  = low_px - (fill_pad * 3);
    float fill_right = high_px - fill_pad;

    win->DrawList->AddRectFilled(
      {pos.x + fill_left,  pos.y + fill_pad},
      {pos.x + fill_right, pos.y + height - fill_pad},
      ColorConvertFloat4ToU32(GImGui->Style.Colors[ImGuiCol_SliderGrab]),
      GImGui->Style.FrameRounding
    );

    // How many pixels on each side of the filled bar are reserved for the
    // grabbers. The bar's invisible button is inset by this amount so the
    // grabber buttons (rendered later, on top) get priority at the edges.
    const float grab_margin = 8.0f;
    float bar_btn_left  = fill_left  + grab_margin;
    float bar_btn_right = fill_right - grab_margin;
    bool  bar_wide_enough = (bar_btn_right > bar_btn_left);

    // 1) Drag the filled bar to move the whole range
    {
      std::string bar_id = std::string(id) + "_bar";
      PushID(bar_id.c_str());

      if (bar_wide_enough)
      {
        SetCursorScreenPos({pos.x + bar_btn_left, pos.y});
        ImGui::InvisibleButton(bar_id.c_str(), {bar_btn_right - bar_btn_left, height});

        if (IsItemHovered() || IsItemActive())
          ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);

        if (IsItemActive() && IsMouseDragging(0))
        {
          float mouse_offset_px = GetIO().MousePos.x - (pos.x + fill_left);
          float delta_value     = (mouse_offset_px - (fill_right - fill_left) * 0.5f) * scale;
          t range = high - low;

          low  += (t)delta_value;
          high += (t)delta_value;

          if (low < min)  { low = min;  high = min + range; }
          if (high > max) { high = max; low  = max - range; }

          clip(low,  min, max);
          clip(high, min, max);
          changed = true;
        }
      }

      PopID();
    }

    // 2) Click on empty track area -> snap nearest grabber to mouse
    {
      std::string track_id = std::string(id) + "_track";
      PushID(track_id.c_str());

      SetCursorScreenPos(pos);
      ImGui::InvisibleButton(track_id.c_str(), {width, height});

      // Show ResizeEW over the visible filled bar, Hand everywhere else.
      if (IsItemHovered() || IsItemActive())
      {
        float mouse_px = GetIO().MousePos.x - pos.x;
        bool over_bar  = (mouse_px >= fill_left) && (mouse_px <= fill_right);
        ImGui::SetMouseCursor(over_bar ? ImGuiMouseCursor_ResizeEW : ImGuiMouseCursor_Hand);
      }

      // Only act when the mouse first goes down outside the filled bar.
      if (IsItemActivated())
      {
        float mouse_px    = GetIO().MousePos.x - pos.x;
        float mouse_value = mouse_px * scale;

        bool inside_bar = (mouse_px >= fill_left) && (mouse_px <= fill_right);
        if (!inside_bar)
        {
          float dist_low  = fabsf(mouse_value - (float)low);
          float dist_high = fabsf(mouse_value - (float)high);

          if (dist_low <= dist_high)
            low  = (t)mouse_value;
          else
            high = (t)mouse_value;

          clip(low,  min, max);
          clip(high, min, max);
          changed = true;
        }
      }

      // Continue dragging the snapped grabber while mouse is held
      if (IsItemActive() && IsMouseDragging(0))
      {
        float mouse_px    = GetIO().MousePos.x - pos.x;
        float mouse_value = mouse_px * scale;

        float dist_low  = fabsf(mouse_value - (float)low);
        float dist_high = fabsf(mouse_value - (float)high);

        if (dist_low <= dist_high)
          low  = (t)mouse_value;
        else
          high = (t)mouse_value;

        clip(low,  min, max);
        clip(high, min, max);
        changed = true;
      }

      PopID();
    }

    // Individual grabber handles (drawn last so they sit on top)
    if (drawGrabber(id, pos, low,  min, max, width, height, 0)) changed = true;
    if (drawGrabber(id, pos, high, min, max, width, height, 1)) changed = true;

    if (low >= high)
      std::swap(low, high);

    SetCursorScreenPos({pos.x + width + style.ItemInnerSpacing.x, pos.y - 1});
    return changed;
  }

  bool RangeSliderInt(const char *id, int *low, int *high, const int &min, const int &max)
  {
    bool r = RangeSlider<int>(id, min, max, *low, *high);

    ImVec2 framePadding = ImGui::GetStyle().FramePadding;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(framePadding.x, framePadding.y - 1));
    ImGui::SetNextItemWidth(40);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 1);
    if (ImGui::InputInt(("##Val1_" + std::string(id)).c_str(), low, 0))
      r = true;
    ImGui::SameLine(0);
    ImGui::SetNextItemWidth(40);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 1);
    if (ImGui::InputInt(("##Val2_" + std::string(id)).c_str(), high, 0))
      r = true;
    ImGui::PopStyleVar();

    clip(*low,  min, max);
    clip(*high, min, max);
    return r;
  }

  bool RangeSliderFloat(const char *id, float *low, float *high, const float &min, const float &max)
  {
    bool r = RangeSlider<float>(id, min, max, *low, *high);

    ImVec2 framePadding = ImGui::GetStyle().FramePadding;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(framePadding.x, framePadding.y - 1));
    ImGui::SetNextItemWidth(60);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 1);
    if (ImGui::InputFloat(("##Val1_" + std::string(id)).c_str(), low, 0))
      r = true;
    ImGui::SameLine(0);
    ImGui::SetNextItemWidth(60);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 1);
    if (ImGui::InputFloat(("##Val2_" + std::string(id)).c_str(), high, 0))
      r = true;
    ImGui::PopStyleVar();

    clip(*low,  min, max);
    clip(*high, min, max);
    return r;
  }

} // namespace ImGui