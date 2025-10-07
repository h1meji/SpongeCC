#include "gui.h"
#include "pch.h"

#include "sponge.h"
#include "notification/notification.h"

//
// Function for rendering static item such as notification or text with information.
//
void Sponge::Gui::RenderHud()
{
  ImGui::Text("%s %s", Sponge::ClientName, Sponge::ClientVersion);
  Notification::Render();
}