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

  ImGui::SetNextWindowSize(ImVec2(820.f, 450.f));
  ImGui::Begin("sponge_menu", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

  Components::ColoredText(Sponge::ClientName, Settings::Style::text_color);

  std::string placeholder_string = Components::StyleFormat("Search Modules...");
  ImVec2 placeholder_string_size = ImGui::CalcTextSize(placeholder_string.c_str());
  ImGui::SameLine((ImGui::GetWindowWidth() / 2) - placeholder_string_size.x / 2);

  ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 3.f);

  // search bar
  {
    // ImVec2 cursor_pos = ImGui::GetCursorPos();
    // ImVec2 window_pos = ImGui::GetWindowPos();

    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.f, 0.f, 0.f, 0.f));

    static char search_buffer[128] = "";

    ImGui::SetNextItemWidth(placeholder_string_size.x);
    ImGui::InputTextWithHint("##search_bar", placeholder_string.c_str(), search_buffer, IM_ARRAYSIZE(search_buffer));

    // The original ideas was to put an underline to the searchbar, but I liked it more without the bar...

    // ImDrawList *dl = ImGui::GetWindowDrawList();
    // dl->AddLine(
    //     ImVec2((window_pos.x + cursor_pos.x) + 3.f, (window_pos.y + cursor_pos.y + placeholder_string_size.y + 2.f)),
    //     ImVec2((window_pos.x + cursor_pos.x) + 2.f + placeholder_string_size.x, (window_pos.y + cursor_pos.y + placeholder_string_size.y + 2.f)),
    //     ImColor(Gui::NormalizeRGB(192, 190, 190)),
    //     1.0f);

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

  // ImGui::SetCursorPosX(0);
  // ImGui::BeginChild(8888, ImVec2(ImGui::GetWindowWidth(), (ImGui::GetWindowHeight() - ImGui::GetCursorPosY() * 2) + 8));

  // ImGui::EndChild();

  float separator_thickness = 2.0f;
  float left_width = 100.0f;
  float bottom_height = 100.0f;

  // Get available region
  ImVec2 avail = ImVec2(ImGui::GetWindowWidth(), (ImGui::GetWindowHeight() - ImGui::GetCursorPosY() * 2) + 6);
  ImVec2 start = ImGui::GetCursorScreenPos();

  // ---------------- LEFT SIDE ----------------
  ImGui::BeginGroup();

  // Top-left (fills remaining height)
  float top_height = avail.y - bottom_height - separator_thickness;

  ImGui::BeginChild("left_top", ImVec2(left_width, top_height), false);
  // content later
  ImGui::EndChild();

  // Horizontal separator
  dl->AddLine(
      ImVec2(start.x, start.y + top_height),
      ImVec2(start.x + left_width, start.y + top_height),
      ImGui::GetColorU32(ImGuiCol_Separator),
      separator_thickness);

  // Bottom-left (fixed height)
  ImGui::BeginChild("left_bottom", ImVec2(left_width, bottom_height), false);

  if (ImGui::Button("Detach"))
  {
    Sponge::isRunning = false;
  }

  ImGui::EndChild();

  ImGui::EndGroup();

  // ---------------- VERTICAL SEPARATOR ----------------
  dl->AddLine(
      ImVec2(start.x + left_width, start.y),
      ImVec2(start.x + left_width, start.y + avail.y),
      ImGui::GetColorU32(ImGuiCol_Separator),
      separator_thickness);

  // ---------------- RIGHT SIDE ----------------
  ImGui::SameLine();

  ImGui::BeginChild(
      "right_main",
      ImVec2(avail.x - left_width - separator_thickness, avail.y),
      false);
  // content later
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
  ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(cursorPos.x, cursorPos.y + 9.f), 3.f, IM_COL32(81, 251, 87, 255));
  ImGui::Dummy(ImVec2(2, 0));

  ImGui::SameLine();

  int active_modules = 13;
  Components::ColoredText(std::string(std::to_string(13) + " modules active").c_str(), Settings::Style::text_color, Fonts::JetBrains12);

  ImVec2 credits_str_size = Fonts::CalcTextSize(Fonts::JetBrains12, 12, "by himeji.");
  ImGui::SameLine(ImGui::GetWindowWidth() - credits_str_size.x - 10.f);
  Components::ColoredText("by himeji.", Settings::Style::text_color, Fonts::JetBrains12);

  ImGui::End();
}