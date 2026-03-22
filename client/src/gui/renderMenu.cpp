#include "gui.h"
#include "pch.h"

#include "sponge.h"
#include "modules/modules.h"
#include "config/config.h"
#include "util/logger.h"
#include "config/settings.h"
#include "gui/components.h"
#include "notification/notification.h"
#include "modules/modules.h"

void Sponge::Gui::RenderMenu()
{
  static int selectedCategory = 0;
  static std::vector<Modules::Category> categories = Modules::GetCategories();

  ImGui::SetNextWindowSize(ImVec2(820.f, 450.f));
  ImGui::Begin("sponge_menu", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

  Components::ColoredText(Sponge::ClientName, Settings::Style::text_color);

  std::string placeholder_string = Components::StyleFormat("Search Modules...");
  ImVec2 placeholder_string_size = ImGui::CalcTextSize(placeholder_string.c_str());
  ImGui::SameLine((ImGui::GetWindowWidth() / 2) - placeholder_string_size.x / 2);

  ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 3.f);

  // search bar
  static char search_buffer[128] = "";
  {
    static int prevCategory = selectedCategory;
    // ImVec2 cursor_pos = ImGui::GetCursorPos();
    // ImVec2 window_pos = ImGui::GetWindowPos();

    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.f, 0.f, 0.f, 0.f));

    ImGui::SetNextItemWidth(placeholder_string_size.x);
    ImGui::InputTextWithHint("##search_bar", placeholder_string.c_str(), search_buffer, IM_ARRAYSIZE(search_buffer));

    // The original ideas was to put an underline to the searchbar, but I liked it more without the bar...

    // ImDrawList *dl = ImGui::GetWindowDrawList();
    // dl->AddLine(
    //     ImVec2((window_pos.x + cursor_pos.x) + 3.f, (window_pos.y + cursor_pos.y + placeholder_string_size.y + 2.f)),
    //     ImVec2((window_pos.x + cursor_pos.x) + 2.f + placeholder_string_size.x, (window_pos.y + cursor_pos.y + placeholder_string_size.y + 2.f)),
    //     ImColor(Gui::NormalizeRGB(192, 190, 190)),
    //     1.0f);

    if (search_buffer[0] != '\0')
    {
      if (selectedCategory != -100)
        prevCategory = selectedCategory;
      selectedCategory = -100;
    }
    else if (selectedCategory == -100)
    {
      selectedCategory = prevCategory;
    }

    ImGui::PopStyleColor();
  }

  ImVec2 version_str_size = Fonts::CalcTextSize(Fonts::JetBrains12, 12, Components::StyleFormat(Sponge::ClientVersion).c_str());
  ImGui::SameLine(ImGui::GetWindowWidth() - version_str_size.x - 10.f);
  ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 3.f);
  Components::ColoredText(Sponge::ClientVersion, Settings::Style::text_color, Fonts::JetBrains12);

  ImVec2 min = ImGui::GetWindowPos();
  ImVec2 max = ImVec2(
      min.x + ImGui::GetWindowWidth(),
      ImGui::GetCursorScreenPos().y);

  ImDrawList *dl = ImGui::GetWindowDrawList();
  dl->AddLine(
      ImVec2(min.x, max.y),
      ImVec2(max.x, max.y),
      ImGui::GetColorU32(ImGuiCol_Separator),
      2.0f);

  ImGui::Dummy(ImVec2(0, 2)); // advance cursor

  ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX() - 10, ImGui::GetCursorPosY() - 6));

  float separator_thickness = 2.0f;
  float left_width = 100.0f;
  float bottom_height = 100.0f;

  ImVec2 avail = ImVec2(ImGui::GetWindowWidth(), (ImGui::GetWindowHeight() - ImGui::GetCursorPosY() * 2) + 6);
  ImVec2 start = ImGui::GetCursorScreenPos();

  ImGui::BeginGroup();

  float top_height = avail.y - bottom_height - separator_thickness;

  ImGui::BeginChild("left_top", ImVec2(left_width, top_height), false);

  ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 8.f);

  // categories
  for (int i = 0; i < categories.size(); i++)
  {
    if (Components::CategoryButton(Components::StyleFormat(Modules::CategoryToString(categories[i]).c_str()).c_str(), Settings::Style::text_color, i == selectedCategory))
    {
      selectedCategory = i;
    }
  }

  ImGui::EndChild();

  dl->AddLine(
      ImVec2(start.x, start.y + top_height),
      ImVec2(start.x + left_width, start.y + top_height),
      ImGui::GetColorU32(ImGuiCol_Separator),
      separator_thickness);

  ImGui::BeginChild("left_bottom", ImVec2(left_width, bottom_height), false);

  ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 8.f);

  if (Components::CategoryButton(Components::StyleFormat("Settings").c_str(), Settings::Style::text_color, -1 == selectedCategory))
  {
    selectedCategory = -1;
  }

  if (Components::CategoryButton(Components::StyleFormat("Configs").c_str(), Settings::Style::text_color, -2 == selectedCategory))
  {
    selectedCategory = -2;
  }

  if (Components::CategoryButton(Components::StyleFormat("Detach").c_str(), Settings::Style::red_color, false))
  {
    Sponge::isRunning = false;
  }

  ImGui::EndChild();

  ImGui::EndGroup();

  dl->AddLine(
      ImVec2(start.x + left_width, start.y),
      ImVec2(start.x + left_width, start.y + avail.y),
      ImGui::GetColorU32(ImGuiCol_Separator),
      separator_thickness);

  ImGui::SameLine();

  ImGui::BeginChild("right_main", ImVec2(avail.x - left_width - separator_thickness, avail.y), false);

  // settings
  if (selectedCategory == -1)
  {
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 10.f);

    Components::Checkbox("Lowercase Style", &Settings::Style::lowercase);
    if (Components::SliderInt("Window Rounding", &Settings::Style::window_rounding, 0, 100))
    {
      ImGuiStyle &style = ImGui::GetStyle();
      style.WindowRounding = Settings::Style::window_rounding;
      style.ChildRounding = Settings::Style::window_rounding;
      style.GrabRounding = Settings::Style::hud_rounding;
    }
    if (Components::SliderInt("Hud Rounding", &Settings::Style::hud_rounding, 0, 36))
    {
      ImGuiStyle &style = ImGui::GetStyle();
      style.FrameRounding = Settings::Style::hud_rounding;
      style.GrabRounding = Settings::Style::hud_rounding;
    }

    Components::HorizontalSeperator();

    if (Components::ColorPicker("Accent Color", Settings::Style::accent_color))
    {
      ImGuiStyle &style = ImGui::GetStyle();
      ImVec4 *colors = style.Colors;
      colors[ImGuiCol_FrameBg] = Gui::FloatToImVec4(Settings::Style::accent_color);
      colors[ImGuiCol_FrameBgActive] = Gui::FloatToImVec4(Settings::Style::accent_color);
      colors[ImGuiCol_FrameBgHovered] = Gui::FloatToImVec4(Settings::Style::accent_color);
    }
    if (Components::ColorPicker("Accent Color 2", Settings::Style::accent_color2))
    {
      ImGuiStyle &style = ImGui::GetStyle();
      ImVec4 *colors = style.Colors;
      colors[ImGuiCol_CheckMark] = Gui::FloatToImVec4(Settings::Style::accent_color2);
      colors[ImGuiCol_SliderGrab] = Gui::FloatToImVec4(Settings::Style::accent_color2);
      colors[ImGuiCol_SliderGrabActive] = Gui::FloatToImVec4(Settings::Style::accent_color2);
    }
    if (Components::ColorPicker("Background Color", Settings::Style::background_color))
    {
      ImGuiStyle &style = ImGui::GetStyle();
      ImVec4 *colors = style.Colors;
      colors[ImGuiCol_WindowBg] = Gui::FloatToImVec4(Settings::Style::background_color);
    }
    Components::ColorPicker("Hud Background Color", Settings::Style::hud_background_color);
    Components::ColorPicker("Text Color", Settings::Style::text_color);
    {
      ImGuiStyle &style = ImGui::GetStyle();
      ImVec4 *colors = style.Colors;
      colors[ImGuiCol_Text] = Gui::FloatToImVec4(Settings::Style::text_color);
    }
    Components::ColorPicker("Red Color", Settings::Style::red_color);
    Components::ColorPicker("Green Color", Settings::Style::green_color);
  }

  // configs
  if (selectedCategory == -2)
  {
    static char buffer[256] = "";
    ImGui::InputText("Config Name", buffer, sizeof(buffer));
    if (ImGui::Button("Save Config"))
    {
      if (Config::SaveConfig(buffer))
      {
        LOG_INFO("Saved config: %s", buffer);
        Notification::AddNotification(("Saved config: " + std::string(buffer)).c_str(), ImVec4(0.3f, 1.0f, 0.3f, 1.0f));
      }
    }
    // Load selected config button
    static int selectedIndex = 0;
    std::vector<std::string> configs = Config::GetConfigList();

    std::string buttonText = "Load '" + configs[selectedIndex] + "'";
    if (ImGui::Button(buttonText.c_str()) && selectedIndex < configs.size())
    {
      if (Config::LoadConfig(selectedIndex))
      {
        LOG_INFO("Loaded config: %d (%s)", selectedIndex, configs[selectedIndex]);
        Notification::AddNotification(("Loaded config: " + configs[selectedIndex]).c_str(), ImVec4(0.3f, 1.0f, 0.3f, 1.0f));
      }
    }
    // Selection box of configs
    for (int i = 0; i < configs.size(); i++)
    {
      std::string name = configs[i];
      bool isSelected = i == selectedIndex;

      if (ImGui::Selectable(name.c_str(), isSelected))
      {
        selectedIndex = i;
      }
    }
  }

  // category based
  if (selectedCategory >= 0)
  {
    bool drewAnything = false;
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5.f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(Gui::FloatToImVec4(Settings::Style::background_color)));
    for (int i = 0; i < Modules::m_modules.size(); i++)
    {
      ModuleBase *module = Modules::m_modules[i].get();
      if (module->GetCategory() != categories[selectedCategory])
        continue;

      drewAnything = true;

      ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.f);
      ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 6.f);

      if (module->IsEnabled())
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(Gui::FloatToImVec4(Settings::Style::green_color)));
      else
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(Gui::FloatToImVec4(Settings::Style::red_color)));
      ImGui::BeginChild((i + 1) * (selectedCategory + 1), ImVec2(ImGui::GetWindowWidth() - 20.f, 40.f), true);

      Components::ColoredText(Components::StyleFormat(module->GetName().c_str()).c_str(), Settings::Style::text_color);

      ImGui::EndChild();
      ImGui::PopStyleColor(1);

      if (ImGui::IsItemClicked())
      {
        module->Toggle();
      }
    }
    ImGui::PopStyleColor(1);

    if (!drewAnything)
    {
      // Submit something so ImGui is happy
      ImGui::Dummy(ImVec2(0.f, 0.f));
    }
  }

  // searching
  if (selectedCategory == -100)
  {
    bool drewAnything = false;
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5.f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(Gui::FloatToImVec4(Settings::Style::background_color)));
    for (int i = 0; i < Modules::m_modules.size(); i++)
    {
      ModuleBase *module = Modules::m_modules[i].get();
      if (!Strings::ContainsIgnoreCase(module->GetName().c_str(), search_buffer))
        continue;

      drewAnything = true;

      ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.f);
      ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 6.f);

      if (module->IsEnabled())
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(Gui::FloatToImVec4(Settings::Style::green_color)));
      else
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(Gui::FloatToImVec4(Settings::Style::red_color)));
      ImGui::BeginChild((i + 1) * (selectedCategory + 1), ImVec2(ImGui::GetWindowWidth() - 20.f, 40.f), true);

      Components::ColoredText(Components::StyleFormat(module->GetName().c_str()).c_str(), Settings::Style::text_color);

      ImGui::EndChild();
      ImGui::PopStyleColor(1);

      if (ImGui::IsItemClicked())
      {
        module->Toggle();
      }
    }
    ImGui::PopStyleColor(1);

    if (!drewAnything)
    {
      // Submit something so ImGui is happy
      ImGui::Dummy(ImVec2(0.f, 0.f));
    }
  }

  ImGui::EndChild();

  ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 5);

  min = ImGui::GetWindowPos();
  max = ImVec2(
      min.x + ImGui::GetWindowWidth(),
      ImGui::GetCursorScreenPos().y);

  dl->AddLine(
      ImVec2(min.x, max.y),
      ImVec2(max.x, max.y),
      ImGui::GetColorU32(ImGuiCol_Separator),
      2.0f);

  ImGui::Dummy(ImVec2(0, 2)); // advance cursor

  ImVec2 windowPos = ImGui::GetWindowPos();
  ImVec2 windowSize = ImGui::GetWindowSize();

  ImVec2 cursorPos = ImGui::GetCursorScreenPos();
  ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(cursorPos.x, cursorPos.y + 9.f), 3.f, ImColor(Gui::FloatToImVec4(Settings::Style::green_color)));
  ImGui::Dummy(ImVec2(2, 0));

  ImGui::SameLine();

  int active_modules = Modules::GetActiveModulesCount();
  Components::ColoredText(std::string(std::to_string(active_modules) + " modules active").c_str(), Settings::Style::text_color, Fonts::JetBrains12);

  ImVec2 credits_str_size = Fonts::CalcTextSize(Fonts::JetBrains12, 12, "by himeji.");
  ImGui::SameLine(ImGui::GetWindowWidth() - credits_str_size.x - 10.f);
  Components::ColoredText("by himeji.", Settings::Style::text_color, Fonts::JetBrains12);

  ImGui::End();
}