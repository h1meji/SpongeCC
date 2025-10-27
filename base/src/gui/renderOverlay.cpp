#include "gui.h"
#include "pch.h"

#include "modules/modules.h"
#include "util/camera.h"
#include "sdk/clientCache.h"

//
// Function for rendering non-staic items such as Player ESP.
//
void Sponge::Gui::RenderOverlay()
{
  for (const std::unique_ptr<ModuleBase> &module : Sponge::Modules::m_modules)
  {
    module->RenderOverlay();
  }

  Vector2 screenPos;
  if (CameraUtils::WorldToScreen(Vector3(0.f, 64.f, 0.f), screenPos))
  {
    ImGui::GetWindowDrawList()->AddCircleFilled(screenPos.ToImVec2(), 10.f, IM_COL32(255, 255, 255, 255));
  }
}