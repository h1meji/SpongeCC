#pragma once

#include <vector>
#include <memory>

#include "modules/moduleBase.h"

namespace Sponge::Modules
{
  bool Initialize();
  void Shutdown();

  void UpdateModules();
  void RenderOverlay();
  void RenderHud();

  int GetActiveModulesCount();

  inline std::vector<std::unique_ptr<ModuleBase>> m_modules;
}