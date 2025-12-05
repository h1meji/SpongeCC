#pragma once

#include <chrono>
#include <random>

#include <windows.h>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"

class NoRightClickDelay : public ModuleBase
{
public:
  void Update()
  {
    if (Sponge::ClientCache::isInGui || Sponge::Gui::menuOpen)
      return;

    Sponge::SDK::minecraft->SetRightClickDelayTimer(0);
  }

  void RenderOverlay() {};
  void RenderHud() {};
  void RenderMenu()
  {
    ImGui::Checkbox("Enabled##nrcd", &Sponge::Settings::NoRightClickDelay::Enabled);
  }

  bool IsEnabled() { return Sponge::Settings::NoRightClickDelay::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::NoRightClickDelay::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::NoRightClickDelay::Enabled = !Sponge::Settings::NoRightClickDelay::Enabled;
    return Sponge::Settings::NoRightClickDelay::Enabled;
  }

  std::string GetName() { return m_name; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::NoRightClickDelay::Key; }

private:
  std::string m_name = "No Right Click Delay";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::UTIL;
};