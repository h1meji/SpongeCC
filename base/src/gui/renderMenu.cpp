#include "gui.h"
#include "pch.h"

#include "sponge.h"
#include "modules/modules.h"
#include "config/config.h"
#include "util/logger.h"

#include "notification/notification.h"

void Sponge::Gui::RenderMenu()
{
  ImGui::Begin("Sponge Menu");

  if (ImGui::Button("Detach"))
  {
    Sponge::isRunning = false;
  }

  ImGui::Separator();

  ImGui::BeginTabBar("menu_tabs");

  for (const std::unique_ptr<ModuleBase> &module : Sponge::Modules::m_modules)
  {
    if (ImGui::BeginTabItem(module->GetName().c_str()))
    {
      module->RenderMenu();

      ImGui::EndTabItem();
    }
  }

  ImGui::EndTabBar();

  ImGui::End();

  RenderHookTester();

  //
  // Config Menu
  //
  ImGui::Begin("Config Menu");

  // Input + save button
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

  if (configs.empty())
  {
    ImGui::TextDisabled("No saved configs");
    ImGui::End();
    return;
  }

  // a config can be deleted from disk while it's selected
  selectedIndex = std::clamp(selectedIndex, 0, static_cast<int>(configs.size()) - 1);

  std::string buttonText = "Load '" + configs[selectedIndex] + "'";
  if (ImGui::Button(buttonText.c_str()))
  {
    if (Config::LoadConfig(selectedIndex))
    {
      LOG_INFO("Loaded config: %d", selectedIndex);
      Notification::AddNotification(("Loaded config: " + std::to_string(selectedIndex)).c_str(), ImVec4(0.3f, 1.0f, 0.3f, 1.0f));
    }
  }
  // Selection box of configs
  for (int i = 0; i < (int)configs.size(); i++)
  {
    std::string name = configs[i];
    bool isSelected = i == selectedIndex;

    if (ImGui::Selectable(name.c_str(), isSelected))
    {
      selectedIndex = i;
    }
  }

  ImGui::End();
}