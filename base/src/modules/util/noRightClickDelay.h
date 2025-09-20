#pragma once

#include <chrono>
#include <random>

#include <windows.h>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"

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
    ImGui::Checkbox("Enabled##nrcd", &this->enabled);
  }

  bool IsEnabled() { return enabled; }
  void SetEnabled(bool v) { enabled = v; }
  bool Toggle()
  {
    enabled = !enabled;
    return enabled;
  }

  std::string GetName() { return m_name; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return key; }

private:
  std::string m_name = "No Right Click Delay";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::UTIL;

  bool enabled = true;
  int key = 0x0;

};