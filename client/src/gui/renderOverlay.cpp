#include "gui.h"
#include "pch.h"

#include <format>

#include "modules/modules.h"
#include "util/camera.h"
#include "sdk/clientCache.h"
#include "util/performance.h"

//
// Function for rendering non-staic items such as Player ESP.
//
void Sponge::Gui::RenderOverlay()
{
  Performance::OverlayCall();

  Sponge::Modules::RenderOverlay();
}