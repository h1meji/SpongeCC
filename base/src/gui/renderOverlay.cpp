#include "gui.h"
#include "pch.h"

#include <format>

#include "modules/modules.h"
#include "util/camera.h"
#include "sdk/clientCache.h"

//
// Function for rendering non-staic items such as Player ESP.
//
void Sponge::Gui::RenderOverlay()
{
  static auto lastTime = std::chrono::high_resolution_clock::now();
  static uint32_t frames = 0;
  frames++;
  auto now = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> elapsed = now - lastTime;
  if (elapsed.count() >= 1.0)
  {
    Sponge::overlayFps = frames / static_cast<float>(elapsed.count());
    frames = 0;
    lastTime = now;
  }

  for (const std::unique_ptr<ModuleBase> &module : Sponge::Modules::m_modules)
  {
    module->RenderOverlay();
  }

  for (auto plyr : ClientCache::players)
  {
    Vector2 screenPos;
    if (CameraUtils::WorldToScreen(plyr.GetRenderPos(ClientCache::renderPosition, ClientCache::renderPartialTicks), screenPos))
    {
      std::string text = std::format("{} | {:.2f}/{:.2f}", plyr.name, plyr.health, plyr.maxHealth);

      ImGui::GetWindowDrawList()->AddText(screenPos.ToImVec2(), IM_COL32(255, 255, 255, 255), text.c_str());
    }
  }
}