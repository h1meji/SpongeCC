#include "gui.h"
#include "pch.h"

#include "sponge.h"

void Sponge::Gui::RenderOverlay()
{
  ImGui::Text("%s %s", Sponge::ClientName, Sponge::ClientVersion);
}