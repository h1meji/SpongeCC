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

  const float separator_thickness = 2.0f;
  const float left_width = 100.0f;
  const float module_list_width = 220.0f;
  const ImGuiWindowFlags static_child = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

  // footer = separator line + one line of small text + window padding
  float footer_height = separator_thickness + ImGui::GetStyle().ItemSpacing.y + Fonts::CalcTextSize(Fonts::JetBrains12, 12, "A").y + ImGui::GetStyle().WindowPadding.y;

  ImVec2 body_pos = ImGui::GetCursorPos();
  ImVec2 start = ImGui::GetCursorScreenPos();
  float body_height = ImGui::GetWindowHeight() - body_pos.y - footer_height;
  float content_x = body_pos.x + left_width + separator_thickness;
  float content_width = ImGui::GetWindowWidth() - content_x;

  // Splits the content area into two columns with a separator, returns the column width.
  auto beginColumns = [&]() -> float
  {
    float column_width = (content_width - separator_thickness) / 2.f;
    dl->AddLine(
        ImVec2(start.x + content_x + column_width, start.y),
        ImVec2(start.x + content_x + column_width, start.y + body_height),
        ImGui::GetColorU32(ImGuiCol_Separator),
        separator_thickness);
    return column_width;
  };

  auto beginColumn = [&](const char *id, int index, float column_width, const char *title)
  {
    ImGui::SetCursorPos(ImVec2(content_x + index * (column_width + separator_thickness), body_pos.y));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.f, 10.f));
    ImGui::BeginChild(id, ImVec2(column_width, body_height), ImGuiChildFlags_AlwaysUseWindowPadding, static_child);
    ImGui::PopStyleVar();
    Components::SectionTitle(title);
    ImGui::Dummy(ImVec2(0, 4));
  };

  // ===================== SIDEBAR =====================
  ImGui::BeginChild("sidebar", ImVec2(left_width, body_height), ImGuiChildFlags_None, static_child);

  ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 8.f);

  for (int i = 0; i < categories.size(); i++)
  {
    if (Components::CategoryButton(Components::StyleFormat(Modules::CategoryToString(categories[i]).c_str()).c_str(), Settings::Style::TextColor, i == selectedCategory))
    {
      selectedCategory = i;
      search_buffer[0] = '\0';
    }
  }

  // pin the bottom buttons to the bottom of the sidebar, sized to fit them exactly
  float bottom_height = 8.f + 3 * ImGui::GetFrameHeightWithSpacing();
  ImGui::SetCursorPosY(body_height - bottom_height);

  dl->AddLine(
      ImVec2(start.x, start.y + body_height - bottom_height),
      ImVec2(start.x + left_width, start.y + body_height - bottom_height),
      ImGui::GetColorU32(ImGuiCol_Separator),
      separator_thickness);

  ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 8.f);

  if (Components::CategoryButton(Components::StyleFormat("Settings").c_str(), Settings::Style::TextColor, -1 == selectedCategory))
  {
    selectedCategory = -1;
    search_buffer[0] = '\0';
  }

  if (Components::CategoryButton(Components::StyleFormat("Configs").c_str(), Settings::Style::TextColor, -2 == selectedCategory))
  {
    selectedCategory = -2;
    search_buffer[0] = '\0';
  }

  if (Components::CategoryButton(Components::StyleFormat("Detach").c_str(), Settings::Style::RedColor, false))
  {
    Sponge::isRunning = false;
  }

  ImGui::EndChild();

  dl->AddLine(
      ImVec2(start.x + left_width, start.y),
      ImVec2(start.x + left_width, start.y + body_height),
      ImGui::GetColorU32(ImGuiCol_Separator),
      separator_thickness);

  // ===================== SETTINGS =====================
  if (selectedCategory == -1)
  {
    float column_width = beginColumns();

    beginColumn("settings_general", 0, column_width, "General");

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

    ImGui::EndChild();

    beginColumn("settings_colors", 1, column_width, "Colors");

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
    if (Components::ColorPicker("Text Color", Settings::Style::TextColor))
    {
      ImGuiStyle &style = ImGui::GetStyle();
      ImVec4 *colors = style.Colors;
      colors[ImGuiCol_Text] = Gui::FloatToImVec4(Settings::Style::TextColor);
    }
    Components::ColorPicker("Red Color", Settings::Style::RedColor);
    Components::ColorPicker("Green Color", Settings::Style::GreenColor);

    ImGui::EndChild();
  }

  // ===================== CONFIGS =====================
  if (selectedCategory == -2)
  {
    float column_width = beginColumns();

    beginColumn("configs_save", 0, column_width, "Save Config");

    static char buffer[256] = "";

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.f);
    ImGui::SetNextItemWidth(Components::RowRight() - ImGui::GetCursorPosX());
    ImGui::InputTextWithHint("##configname", Components::StyleFormat("Enter config name...").c_str(), buffer, sizeof(buffer));

    if (Components::Button("Save Config"))
    {
      if (strlen(buffer) > 0 && Config::SaveConfig(buffer))
      {
        LOG_INFO("Saved config: %s", buffer);
        Notification::AddNotification(
            ("Saved config: " + std::string(buffer)).c_str(),
            ImVec4(0.3f, 1.0f, 0.3f, 1.0f));
      }
    }

    ImGui::EndChild();

    beginColumn("configs_load", 1, column_width, "Load Config");

    static int selectedIndex = 0;
    std::vector<std::string> configs = Config::GetConfigList();

    if (!configs.empty())
    {
      ImGui::PushStyleColor(ImGuiCol_FrameBg, Gui::FloatToImVec4(Settings::Style::HudBackgroundColor));
      ImGui::PushStyleColor(ImGuiCol_FrameBgActive, Gui::FloatToImVec4(Settings::Style::HudBackgroundColor));
      ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, Gui::FloatToImVec4(Settings::Style::HudBackgroundColor));

      // list fills the column, leaving room for the load button below it
      ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.f);
      float list_height = ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing() - ImGui::GetStyle().ItemSpacing.y;
      ImGui::BeginListBox("##configs", ImVec2(Components::RowRight() - ImGui::GetCursorPosX(), list_height));

      for (int i = 0; i < configs.size(); i++)
      {
        bool selected = (i == selectedIndex);
        if (ImGui::Selectable(configs[i].c_str(), selected))
          selectedIndex = i;
      }

      ImGui::EndListBox();
      ImGui::PopStyleColor(3);

      if (Components::Button("Load Selected"))
      {
        if (selectedIndex < configs.size() &&
            Config::LoadConfig(selectedIndex))
        {
          LOG_INFO("Loaded config: %d (%s)", selectedIndex, configs[selectedIndex].c_str());

          Notification::AddNotification(
              ("Loaded config: " + configs[selectedIndex]).c_str(),
              ImVec4(0.3f, 1.0f, 0.3f, 1.0f));
        }
      }
    }
    else
    {
      Components::Description("No configs found.");
    }

    ImGui::EndChild();
  }

  // ===================== MODULES =====================
  if (selectedCategory >= 0 || selectedCategory == -100)
  {
    std::vector<int> visibleModules;
    for (int i = 0; i < Modules::m_modules.size(); i++)
    {
      ModuleBase *module = Modules::m_modules[i].get();
      if (selectedCategory == -100 && !Strings::ContainsIgnoreCase(module->GetName().c_str(), search_buffer))
        continue;

      if (selectedCategory >= 0 && module->GetCategory() != categories[selectedCategory])
        continue;

      visibleModules.push_back(i);
    }

    // the settings panel always shows a module from the list
    if (std::find(visibleModules.begin(), visibleModules.end(), selectedModule) == visibleModules.end())
      selectedModule = visibleModules.empty() ? -1 : visibleModules[0];

    // slim scrollbar for the module list and settings panel
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 4.f);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0.f, 0.f, 0.f, 0.f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, ImGui::GetStyleColorVec4(ImGuiCol_Separator));

    // module list
    ImGui::SetCursorPos(ImVec2(content_x, body_pos.y));
    ImGui::BeginChild("module_list", ImVec2(module_list_width, body_height), ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar);

    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 4.f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(Gui::FloatToImVec4(Settings::Style::BackgroundColor)));
    for (int i : visibleModules)
    {
      ModuleBase *module = Modules::m_modules[i].get();

      ImGui::SetCursorPosX(10.f);
      ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 6.f);

      if (module->IsEnabled())
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(Gui::FloatToImVec4(Settings::Style::GreenColor)));
      else
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(Gui::FloatToImVec4(Settings::Style::RedColor)));

      ImGui::BeginChild(i + 1, ImVec2(module_list_width - 20.f, 40.f), ImGuiChildFlags_Borders, static_child);
      Components::ColoredText(module->GetName().c_str(), Settings::Style::TextColor);

      // show the bound key on the card, the keybind itself is edited in the settings panel
      int key = module->GetKey();
      if (key != 0)
      {
        float keyCol[4] = {0.655f, 0.655f, 0.655f, 1.f};
        ImVec2 keySize = Fonts::CalcTextSize(Fonts::JetBrains10, 10, Keys::keys[key]);
        ImGui::SameLine(ImGui::GetWindowWidth() - keySize.x - 8.f);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2.f);
        Components::ColoredText(Keys::keys[key], keyCol, Fonts::JetBrains10);
      }

      ImGui::EndChild();
      ImGui::PopStyleColor(1);

      ImVec2 cardMin = ImGui::GetItemRectMin();
      ImVec2 cardMax = ImGui::GetItemRectMax();

      if (ImGui::IsItemHovered())
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

      if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
        module->Toggle();

      if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
        selectedModule = i;

      // same indicator the selected category uses
      if (i == selectedModule)
      {
        float x = ImGui::GetWindowPos().x + module_list_width - 2.f;
        ImGui::GetWindowDrawList()->AddLine(
            ImVec2(x, cardMin.y),
            ImVec2(x, cardMax.y),
            ImColor(Gui::FloatToImVec4(Settings::Style::AccentColor)),
            2.0f);
      }
    }
    ImGui::PopStyleColor(1);

    if (visibleModules.empty())
    {
      ImGui::SetCursorPos(ImVec2(10.f, ImGui::GetCursorPosY() + 6.f));
      Components::Description("No modules found.");
    }

    ImGui::Dummy(ImVec2(0.f, 6.f));
    ImGui::EndChild();

    float settings_x = content_x + module_list_width + separator_thickness;
    dl->AddLine(
        ImVec2(start.x + settings_x - separator_thickness, start.y),
        ImVec2(start.x + settings_x - separator_thickness, start.y + body_height),
        ImGui::GetColorU32(ImGuiCol_Separator),
        separator_thickness);

    // module settings
    if (selectedModule != -1)
    {
      ModuleBase *module = Modules::m_modules[selectedModule].get();
      std::string moduleName = module->GetName();

      ImGui::SetCursorPos(ImVec2(settings_x, body_pos.y));
      ImGui::BeginChild("module_settings", ImVec2(ImGui::GetWindowWidth() - settings_x, body_height), ImGuiChildFlags_None, static_child);

      // header: name + keybind, description underneath
      ImGui::SetCursorPos(ImVec2(10.f, 10.f));
      Components::ColoredText(moduleName.c_str(), Settings::Style::TextColor, Fonts::JetBrains16);

      ImGui::SameLine(Components::RowRight() - 120.f);
      Components::KeybindButton(moduleName.c_str(), *module->GetKeyPtr(), true, true);

      ImGui::SetCursorPosX(6.f);
      Components::Description(module->GetDescription().c_str());

      ImGui::Dummy(ImVec2(0, 4));
      ImVec2 line = ImGui::GetCursorScreenPos();
      ImGui::GetWindowDrawList()->AddLine(
          ImVec2(ImGui::GetWindowPos().x, line.y),
          ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowWidth(), line.y),
          ImGui::GetColorU32(ImGuiCol_Separator),
          separator_thickness);
      ImGui::Dummy(ImVec2(0, separator_thickness));

      // settings scroll on their own below the fixed header
      ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.f, 6.f));
      ImGui::BeginChild("module_settings_body", ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding);
      ImGui::PopStyleVar();

      float before = ImGui::GetCursorPosY();
      module->RenderMenu();
      if (ImGui::GetCursorPosY() == before)
        Components::Description("This module has no settings.");
      ImGui::Dummy(ImVec2(0, 4));

      ImGui::EndChild();

      ImGui::EndChild();
    }

    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(1);
  }

  // footer starts right below the body
  ImGui::SetCursorPos(ImVec2(ImGui::GetStyle().WindowPadding.x, body_pos.y + body_height));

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