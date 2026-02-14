#include "modules.h"
#include "pch.h"

#include "modules/combat/leftClicker.h"
#include "modules/util/noRightClickDelay.h"
#include "modules/visual/playerEsp.h"
#include "modules/util/debugHud.h"

bool Sponge::Modules::Initialize()
{
  m_modules.push_back(std::make_unique<LeftClicker>());
  m_modules.push_back(std::make_unique<NoRightClickDelay>());
  m_modules.push_back(std::make_unique<PlayerESP>());
  m_modules.push_back(std::make_unique<DebugHUD>());

  return true;
}

void Sponge::Modules::Shutdown()
{
}

void Sponge::Modules::UpdateModules()
{
  for (const std::unique_ptr<ModuleBase> &module : m_modules)
  {
    if (module->IsEnabled())
    {
      module->Update();
    }
  }
}

void Sponge::Modules::RenderOverlay()
{
  for (const std::unique_ptr<ModuleBase> &module : m_modules)
  {
    if (module->IsEnabled())
    {
      module->RenderOverlay();
    }
  }
}

void Sponge::Modules::RenderHud()
{
  for (const std::unique_ptr<ModuleBase> &module : m_modules)
  {
    if (module->IsEnabled())
    {
      module->RenderHud();
    }
  }
}