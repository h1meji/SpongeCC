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

  Sponge::Modules::RenderOverlay();
}