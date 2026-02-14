#include "gui.h"
#include "pch.h"

#include "sponge.h"
#include "notification/notification.h"
#include "modules/modules.h"
#include "util/performance.h"

//
// Function for rendering static item such as notification or text with information.
//
void Sponge::Gui::RenderHud()
{
  Performance::HudCall();

  Sponge::Modules::RenderHud();

  ImGui::Text("%s %s", Sponge::ClientName, Sponge::ClientVersion);

  Notification::Render();
}