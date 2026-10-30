#pragma once

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "gui/components.h"

class Sprint : public ModuleBase
{
public:
  void Update()
  {
    if (!Sponge::ClientCache::isInGame || Sponge::ClientCache::isInGui || Sponge::Gui::menuOpen)
      return;

    Sponge::SDK::minecraft->GetGameSettings().GetKeyBindSprint().SetPressed(true);
  }

  void RenderOverlay() {};
  void RenderHud() {};
  void RenderMenu()
  {
  }

  bool IsEnabled() { return Sponge::Settings::Sprint::Enabled; }
  void SetEnabled(bool v)
  {
    Sponge::Settings::Sprint::Enabled = v;
    Sponge::SDK::minecraft->GetGameSettings().GetKeyBindSprint().SetPressed(v);
  }
  bool Toggle()
  {
    Sponge::Settings::Sprint::Enabled = !Sponge::Settings::Sprint::Enabled;
    Sponge::SDK::minecraft->GetGameSettings().GetKeyBindSprint().SetPressed(Sponge::Settings::Sprint::Enabled);
    return Sponge::Settings::Sprint::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::Sprint::Key; }
  int *GetKeyPtr() { return &Sponge::Settings::Sprint::Key; }

private:
  std::string m_name = "Sprint";
  std::string m_description = "Keeps sprinting";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::MOVEMENT;
};