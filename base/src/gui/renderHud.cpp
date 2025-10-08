#include "gui.h"
#include "pch.h"

#include "sponge.h"
#include "notification/notification.h"
#include "modules/modules.h"

//
// Function for rendering static item such as notification or text with information.
//
void Sponge::Gui::RenderHud()
{
  for (const std::unique_ptr<ModuleBase> &module : Sponge::Modules::m_modules)
  {
    module->RenderHud();
  }

  ImGui::Text("%s %s", Sponge::ClientName, Sponge::ClientVersion);
  Notification::Render();
}