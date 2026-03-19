#include "gui.h"
#include "pch.h"

#include "sponge.h"
#include "modules/modules.h"
#include "config/config.h"
#include "util/logger.h"
#include "config/settings.h"
#include "gui/components.h"
#include "notification/notification.h"

void Sponge::Gui::RenderMenu()
{
  // ImGui::Begin("Sponge Menu");

  // if (ImGui::Button("Detach"))
  // {
  //   Sponge::isRunning = false;
  // }

  // ImGui::Separator();

  // ImGui::BeginTabBar("menu_tabs");

  // if (ImGui::BeginTabItem("Style"))
  // {
  //   ImGui::Checkbox("Lowercase Style", &Settings::Style::lowercase);

  //   ImGui::EndTabItem();
  // }

  // for (const std::unique_ptr<ModuleBase> &module : Sponge::Modules::m_modules)
  // {
  //   if (ImGui::BeginTabItem(module->GetName().c_str()))
  //   {
  //     module->RenderMenu();

  //     ImGui::EndTabItem();
  //   }
  // }

  // ImGui::EndTabBar();

  // ImGui::End();

  // //
  // // Config Menu
  // //
  // ImGui::Begin("Config Menu");

  // // Input + save button
  // static char buffer[256] = "";
  // ImGui::InputText("Config Name", buffer, sizeof(buffer));
  // if (ImGui::Button("Save Config"))
  // {
  //   if (Config::SaveConfig(buffer))
  //   {
  //     LOG_INFO("Saved config: %s", buffer);
  //     Notification::AddNotification(("Saved config: " + std::string(buffer)).c_str(), ImVec4(0.3f, 1.0f, 0.3f, 1.0f));
  //   }
  // }
  // // Load selected config button
  // static int selectedIndex = 0;
  // std::vector<std::string> configs = Config::GetConfigList();

  // std::string buttonText = "Load '" + configs[selectedIndex] + "'";
  // if (ImGui::Button(buttonText.c_str()) && selectedIndex < configs.size())
  // {
  //   if (Config::LoadConfig(selectedIndex))
  //   {
  //     LOG_INFO("Loaded config: %d", selectedIndex);
  //     Notification::AddNotification(("Loaded config: " + std::to_string(selectedIndex)).c_str(), ImVec4(0.3f, 1.0f, 0.3f, 1.0f));
  //   }
  // }
  // // Selection box of configs
  // for (int i = 0; i < configs.size(); i++)
  // {
  //   std::string name = configs[i];
  //   bool isSelected = i == selectedIndex;

  //   if (ImGui::Selectable(name.c_str(), isSelected))
  //   {
  //     selectedIndex = i;
  //   }
  // }

  // ImGui::End();

  ImGui::SetNextWindowSize(ImVec2(820.f, 550.f));
  ImGui::Begin("sponge_menu", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);

  Components::ColoredText(Sponge::ClientName, Settings::Style::text_color);

  ImGui::SameLine();

  ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 3.f);

  // search bar
  {
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.f, 0.f, 0.f, 0.f));

    static char search_buffer[128] = "";

    std::string placeholder_string = Components::StyleFormat("Search Modules...");
    ImVec2 placeholder_string_size = ImGui::CalcTextSize(placeholder_string.c_str());

    ImGui::SetNextItemWidth(placeholder_string_size.x);
    ImGui::InputTextWithHint("##search_bar", placeholder_string.c_str(), search_buffer, IM_ARRAYSIZE(search_buffer));

    ImVec2 cursor_pos = ImGui::GetCursorPos();

    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddLine(
        ImVec2(cursor_pos.x - placeholder_string_size.x, cursor_pos.y),
        ImVec2(cursor_pos.x - 5, cursor_pos.y),
        ImGui::GetColorU32(ImGuiCol_Separator),
        200.0f);
    
    ImGui::PopStyleColor();
  }

  ImGui::SameLine();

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
  ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(cursorPos.x, cursorPos.y + 9.f), 3.f, IM_COL32(81, 251, 87, 255));
  ImGui::Dummy(ImVec2(2, 0));

  ImGui::SameLine();

  int active_modules = 13;
  Components::ColoredText(std::string(std::to_string(13) + " modules active").c_str(), Settings::Style::text_color, Fonts::JetBrains12);

  ImGui::SameLine();

  Components::ColoredText("by himeji.", Settings::Style::text_color, Fonts::JetBrains12);

  ImGui::End();
}