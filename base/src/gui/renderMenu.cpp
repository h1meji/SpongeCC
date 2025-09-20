#include "gui.h"
#include "pch.h"

#include "sponge.h"
#include "modules/modules.h"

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
}