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
#include "assets/img/steve.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

void Sponge::Gui::RenderMenu()
{
  static int selectedCategory = 0;
  static std::vector<Modules::Category> categories = Modules::GetCategories();
  static int selectedModule = -1;

  ImGui::SetNextWindowSize(ImVec2(820.f, 450.f));
  ImGui::Begin("sponge_menu", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

  Components::ColoredText(Sponge::ClientName, Settings::Style::TextColor);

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
  Components::ColoredText(Sponge::ClientVersion, Settings::Style::TextColor, Fonts::JetBrains12);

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
    if (Components::CategoryButton(Components::StyleFormat(Modules::CategoryToString(categories[i]).c_str()).c_str(), Settings::Style::TextColor, i == selectedCategory))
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

  if (Components::CategoryButton(Components::StyleFormat("Settings").c_str(), Settings::Style::TextColor, -1 == selectedCategory))
  {
    selectedCategory = -1;
  }

  if (Components::CategoryButton(Components::StyleFormat("Configs").c_str(), Settings::Style::TextColor, -2 == selectedCategory))
  {
    selectedCategory = -2;
  }

  if (Components::CategoryButton(Components::StyleFormat("Detach").c_str(), Settings::Style::RedColor, false))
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

    Components::Checkbox("Lowercase Style", &Settings::Style::Lowercase);
    if (Components::SliderInt("Window Rounding", &Settings::Style::WindowRounding, 0, 100))
    {
      ImGuiStyle &style = ImGui::GetStyle();
      style.WindowRounding = Settings::Style::WindowRounding;
      style.ChildRounding = Settings::Style::WindowRounding;
      style.GrabRounding = Settings::Style::HudRounding;
    }
    if (Components::SliderInt("Hud Rounding", &Settings::Style::HudRounding, 0, 36))
    {
      ImGuiStyle &style = ImGui::GetStyle();
      style.FrameRounding = Settings::Style::HudRounding;
      style.GrabRounding = Settings::Style::HudRounding;
    }

    Components::HorizontalSeperator();

    if (Components::ColorPicker("Accent Color", Settings::Style::AccentColor))
    {
      ImGuiStyle &style = ImGui::GetStyle();
      ImVec4 *colors = style.Colors;
      colors[ImGuiCol_FrameBg] = Gui::FloatToImVec4(Settings::Style::AccentColor);
      colors[ImGuiCol_FrameBgActive] = Gui::FloatToImVec4(Settings::Style::AccentColor);
      colors[ImGuiCol_FrameBgHovered] = Gui::FloatToImVec4(Settings::Style::AccentColor);
    }
    if (Components::ColorPicker("Accent Color 2", Settings::Style::AccentColor2))
    {
      ImGuiStyle &style = ImGui::GetStyle();
      ImVec4 *colors = style.Colors;
      colors[ImGuiCol_CheckMark] = Gui::FloatToImVec4(Settings::Style::AccentColor2);
      colors[ImGuiCol_SliderGrab] = Gui::FloatToImVec4(Settings::Style::AccentColor2);
      colors[ImGuiCol_SliderGrabActive] = Gui::FloatToImVec4(Settings::Style::AccentColor2);
    }
    if (Components::ColorPicker("Background Color", Settings::Style::BackgroundColor))
    {
      ImGuiStyle &style = ImGui::GetStyle();
      ImVec4 *colors = style.Colors;
      colors[ImGuiCol_WindowBg] = Gui::FloatToImVec4(Settings::Style::BackgroundColor);
    }
    Components::ColorPicker("Hud Background Color", Settings::Style::HudBackgroundColor);
    Components::ColorPicker("Text Color", Settings::Style::TextColor);
    {
      ImGuiStyle &style = ImGui::GetStyle();
      ImVec4 *colors = style.Colors;
      colors[ImGuiCol_Text] = Gui::FloatToImVec4(Settings::Style::TextColor);
    }
    Components::ColorPicker("Red Color", Settings::Style::RedColor);
    Components::ColorPicker("Green Color", Settings::Style::GreenColor);
  }

  // configs
  if (selectedCategory == -2)
  {
    const float totalWidth = 706.0f;
    const float contentWidth = totalWidth; // nice centered column

    // Center the content
    float offset = (totalWidth - contentWidth) * 0.5f;
    ImGui::SetCursorPosX(offset);

    ImGui::BeginGroup();
    ImGui::Spacing();

    // ===================== SAVE =====================
    ImGui::Text("Save Config");
    ImGui::Separator();
    ImGui::Spacing();

    static char buffer[256] = "";

    ImGui::SetNextItemWidth(contentWidth);
    ImGui::InputTextWithHint("##configname", "Enter config name...", buffer, sizeof(buffer));

    ImGui::Spacing();

    ImGui::SetCursorPosX(offset);
    if (ImGui::Button("Save Config", ImVec2(contentWidth, 0)))
    {
      if (strlen(buffer) > 0 && Config::SaveConfig(buffer))
      {
        LOG_INFO("Saved config: %s", buffer);
        Notification::AddNotification(
            ("Saved config: " + std::string(buffer)).c_str(),
            ImVec4(0.3f, 1.0f, 0.3f, 1.0f));
      }
    }

    ImGui::Spacing();
    ImGui::Spacing();

    // ===================== LOAD =====================
    ImGui::SetCursorPosX(offset);
    ImGui::Text("Load Config");
    ImGui::Separator();
    ImGui::Spacing();

    static int selectedIndex = 0;
    std::vector<std::string> configs = Config::GetConfigList();

    if (!configs.empty())
    {
      ImGui::PushStyleColor(ImGuiCol_FrameBg, Gui::FloatToImVec4(Settings::Style::HudBackgroundColor));
      ImGui::PushStyleColor(ImGuiCol_FrameBgActive, Gui::FloatToImVec4(Settings::Style::HudBackgroundColor));
      ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, Gui::FloatToImVec4(Settings::Style::HudBackgroundColor));
      // List
      ImGui::SetCursorPosX(offset);
      ImGui::BeginListBox("##configs", ImVec2(contentWidth, 200));

      for (int i = 0; i < configs.size(); i++)
      {
        bool selected = (i == selectedIndex);
        if (ImGui::Selectable(configs[i].c_str(), selected))
          selectedIndex = i;
      }

      ImGui::EndListBox();
      ImGui::PopStyleColor(3);

      ImGui::Spacing();

      ImGui::SetCursorPosX(offset);
      if (ImGui::Button("Load Selected", ImVec2(contentWidth, 0)))
      {
        if (selectedIndex < configs.size() &&
            Config::LoadConfig(selectedIndex))
        {
          LOG_INFO("Loaded config: %d (%s)", selectedIndex, configs[selectedIndex]);

          Notification::AddNotification(
              ("Loaded config: " + configs[selectedIndex]).c_str(),
              ImVec4(0.3f, 1.0f, 0.3f, 1.0f));
        }
      }
    }
    else
    {
      ImGui::SetCursorPosX(offset);
      ImGui::TextDisabled("No configs found.");
    }

    ImGui::EndGroup();
  }

  // category based
  if (selectedCategory >= 0 || selectedCategory == -100)
  {
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5.f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(Gui::FloatToImVec4(Settings::Style::BackgroundColor)));
    for (int i = 0; i < Modules::m_modules.size(); i++)
    {
      ModuleBase *module = Modules::m_modules[i].get();
      if (selectedCategory == -100 && !Strings::ContainsIgnoreCase(module->GetName().c_str(), search_buffer))
        continue;

      if (selectedCategory >= 0 && module->GetCategory() != categories[selectedCategory])
        continue;

      ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.f);
      ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 6.f);

      if (module->IsEnabled())
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(Gui::FloatToImVec4(Settings::Style::GreenColor)));
      else
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(Gui::FloatToImVec4(Settings::Style::RedColor)));

      if (i != selectedModule)
      {
        ImGui::BeginChild((i + 1) * (selectedCategory + 1), ImVec2(ImGui::GetWindowWidth() - 20.f, 40.f), true);
        std::string moduleName = module->GetName();
        Components::ColoredText(Components::StyleFormat(moduleName.c_str()).c_str(), Settings::Style::TextColor);

        ImVec2 textSize = ImGui::CalcTextSize("[BACKSPACE]");
        ImGui::SameLine(ImGui::GetWindowWidth() - textSize.x - 15.f);

        ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 2.f);
        Components::KeybindButton(moduleName.c_str(), *module->GetKeyPtr(), true, true);
      }

      else if (i == selectedModule)
      {
        ImGui::BeginChild((i + 1) * (selectedCategory + 1), ImVec2(ImGui::GetWindowWidth() - 20.f, 0.f), ImGuiChildFlags_AlwaysAutoResize | ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_None);
        std::string moduleName = module->GetName();
        Components::ColoredText(Components::StyleFormat(module->GetName().c_str()).c_str(), Settings::Style::TextColor);

        ImVec2 textSize = ImGui::CalcTextSize("[BACKSPACE]");
        ImGui::SameLine(ImGui::GetWindowWidth() - textSize.x - 15.f);

        ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 2.f);
        Components::KeybindButton(moduleName.c_str(), *module->GetKeyPtr(), true, true);

        Components::HorizontalSeperator();

        ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 10.f);
        Components::Description(module->GetDescription().c_str());

        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 10.f);
        module->RenderMenu();
        ImGui::Dummy(ImVec2(0, 0));
      }

      ImGui::EndChild();
      ImGui::PopStyleColor(1);

      if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
      {
        module->Toggle();
      }

      if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
      {
        selectedModule = selectedModule == i ? -1 : i;
      }
    }
    ImGui::PopStyleColor(1);

    ImGui::Dummy(ImVec2(0.f, 10.f));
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
  ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(cursorPos.x, cursorPos.y + 9.f), 3.f, ImColor(Gui::FloatToImVec4(Settings::Style::GreenColor)));
  ImGui::Dummy(ImVec2(2, 0));

  ImGui::SameLine();

  int active_modules = Modules::GetActiveModulesCount();
  Components::ColoredText(std::string(std::to_string(active_modules) + " modules active").c_str(), Settings::Style::TextColor, Fonts::JetBrains12);

  ImVec2 credits_str_size = Fonts::CalcTextSize(Fonts::JetBrains12, 12, "by himeji.");
  ImGui::SameLine(ImGui::GetWindowWidth() - credits_str_size.x - 10.f);
  Components::ColoredText("by himeji.", Settings::Style::TextColor, Fonts::JetBrains12);

  ImGui::End();

  // LOG_DEBUG("IMG START");

  // int width, height, channels;
  // unsigned char *data = stbi_load_from_memory(
  //     steve_png,         // your byte array
  //     sizeof(steve_png), // size in bytes
  //     &width,
  //     &height,
  //     &channels,
  //     4 // force RGBA
  // );

  // GLuint texture;
  // glGenTextures(1, &texture);
  // glBindTexture(GL_TEXTURE_2D, texture);

  // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  // glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
  //              GL_RGBA, GL_UNSIGNED_BYTE, data);

  // stbi_image_free(data);

  // ImGui::Begin("Steve");

  // ImGui::Image((ImTextureID)(intptr_t)texture, ImVec2(width, height));

  // ImGui::End();

               
  // LOG_DEBUG("IMG END");
}