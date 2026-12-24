#include "modules.h"
#include "pch.h"

#include "modules/combat/leftClicker.h"
#include "modules/combat/rightClicker.h"
#include "modules/combat/aimAssist.h"
#include "modules/combat/reach.h"
#include "modules/combat/autoWeapon.h"
#include "modules/visual/playerEsp.h"
#include "modules/visual/nametags.h"
#include "modules/util/noRightClickDelay.h"
#include "modules/util/clientBrandChanger.h"
#include "modules/util/spinner.h"
#include "modules/hud/debugHud.h"
#include "modules/hud/infoDock.h"
#include "modules/hud/watermark.h"
#include "modules/movement/sprint.h"
#include "modules/settings/weapons.h"

bool Sponge::Modules::Initialize()
{
  m_modules.push_back(std::make_unique<LeftClicker>());
  m_modules.push_back(std::make_unique<RightClicker>());
  m_modules.push_back(std::make_unique<AimAssist>());
  m_modules.push_back(std::make_unique<Reach>());
  m_modules.push_back(std::make_unique<AutoWeapon>());

  m_modules.push_back(std::make_unique<PlayerESP>());
  m_modules.push_back(std::make_unique<Nametags>());

  m_modules.push_back(std::make_unique<NoRightClickDelay>());
  m_modules.push_back(std::make_unique<ClientBrandChanger>());
  m_modules.push_back(std::make_unique<Spinner>());

  m_modules.push_back(std::make_unique<DebugHUD>());
  m_modules.push_back(std::make_unique<InfoDock>());
  m_modules.push_back(std::make_unique<Watermark>());

  m_modules.push_back(std::make_unique<Sprint>());

  m_modules.push_back(std::make_unique<Weapons>());

  return true;
}

void Sponge::Modules::Shutdown()
{
}

void Sponge::Modules::UpdateModules()
{
  static Keys::KeyTracker moduleKeys;
  for (const std::unique_ptr<ModuleBase> &module : m_modules)
  {
    if (module->GetKey() != 0 && moduleKeys.IsPressed(module->GetKey()) && !Gui::menuOpen)
    {
      module->Toggle();
    }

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

int Sponge::Modules::GetActiveModulesCount()
{
  int count = 0;

  for (const std::unique_ptr<ModuleBase> &module : m_modules)
  {
    if (module->IsEnabled())
    {
      count++;
    }
  }

  return count;
}