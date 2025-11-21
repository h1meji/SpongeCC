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
  static auto lastTime = std::chrono::high_resolution_clock::now();
  static uint32_t frames = 0;
  frames++;
  auto now = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> elapsed = now - lastTime;
  if (elapsed.count() >= 1.0)
  {
    Sponge::hudFps = frames / static_cast<float>(elapsed.count());
    frames = 0;
    lastTime = now;
  }

  for (const std::unique_ptr<ModuleBase> &module : Sponge::Modules::m_modules)
  {
    module->RenderHud();
  }

  ImGui::Text("%s %s", Sponge::ClientName, Sponge::ClientVersion);

  // Debug renders
  ImGui::Text("Hud FPS: %f", Sponge::hudFps);
  ImGui::Text("Overlay FPS: %f", Sponge::overlayFps);
  ImGui::Text("UPS: %f", Sponge::ups);

  Notification::Render();
}