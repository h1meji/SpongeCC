#pragma once

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "gui/components.h"

class NoRightClickDelay : public ModuleBase
{
public:
  void Update()
  {
    if (!Sponge::ClientCache::isInGame || Sponge::ClientCache::isInGui || Sponge::Gui::menuOpen)
      return;

    Sponge::SDK::minecraft->SetRightClickDelayTimer(0);
  }

  void RenderOverlay() {};
  void RenderHud() {};
  void RenderMenu()
  {
  }

  bool IsEnabled() { return Sponge::Settings::NoRightClickDelay::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::NoRightClickDelay::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::NoRightClickDelay::Enabled = !Sponge::Settings::NoRightClickDelay::Enabled;
    return Sponge::Settings::NoRightClickDelay::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::NoRightClickDelay::Key; }
  int* GetKeyPtr() { return &Sponge::Settings::NoRightClickDelay::Key; }

private:
  std::string m_name = "No Right Click Delay";
  std::string m_description = "Removes the built-in delay between right clicks.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::UTIL;
};