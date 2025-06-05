#include "gui.h"
#include "pch.h"

#include "sponge.h"

void Sponge::Gui::RenderMenu()
{
  ImGui::Begin("Menu");

  ImGui::Text("Sponge Menu");

  ImGui::Separator();

  if (ImGui::Button("Detach"))
  {
    Sponge::isRunning = false;
  }

  ImGui::End();
}