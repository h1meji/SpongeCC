#include "gui.h"
#include "pch.h"

#include "modules/modules.h"

//
// Function for rendering non-staic items such as Player ESP.
//
void Sponge::Gui::RenderOverlay()
{
  for (const std::unique_ptr<ModuleBase> &module : Sponge::Modules::m_modules)
  {
    module->RenderOverlay();
  }
}