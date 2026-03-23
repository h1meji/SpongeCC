#pragma once

#include <chrono>
#include <random>

#include <windows.h>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "gui/components.h"

class LeftClicker : public ModuleBase
{
public:
  void Update()
  {
    if (!Sponge::ClientCache::isInGame || Sponge::ClientCache::isInGui || Sponge::Gui::menuOpen)
      return;

    if (Sponge::ClientCache::isLookingAtBlock)
    {
      if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) && !m_fix)
      {
        POINT cursorPos;
        GetCursorPos(&cursorPos);
        SendMessage(Sponge::Gui::windowHandle, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(cursorPos.x, cursorPos.y));
        m_fix = true;
      }
      return;
    }
    m_fix = false;

    long milli = static_cast<long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
    if (m_lastClickTime == 0)
      m_lastClickTime = milli;
    if ((milli - m_lastClickTime) < (1000 / m_nextCps))
      return;

    if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
    {
      POINT cursorPos;
      GetCursorPos(&cursorPos);
      SendMessage(Sponge::Gui::windowHandle, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(cursorPos.x, cursorPos.y));
      SendMessage(Sponge::Gui::windowHandle, WM_LBUTTONUP, 0, MAKELPARAM(cursorPos.x, cursorPos.y));

      m_lastClickTime = milli;

      std::random_device rd;
      std::mt19937 gen(rd());
      std::uniform_int_distribution<> distrib(Sponge::Settings::LeftClicker::MinCps, Sponge::Settings::LeftClicker::MaxCps);
      m_nextCps = distrib(gen);
    }
  }

  void RenderOverlay() {};
  void RenderHud() {};
  void RenderMenu()
  {
    // Sponge::Gui::Components::SliderInt("Min CPS", &Sponge::Settings::LeftClicker::MinCps, 1, Sponge::Settings::LeftClicker::MaxCps, "%d CPS");
    // Sponge::Gui::Components::SliderInt("Max CPS", &Sponge::Settings::LeftClicker::MaxCps, Sponge::Settings::LeftClicker::MinCps, 30, "%d CPS");
    Sponge::Gui::Components::RangeInt("CPS", &Sponge::Settings::LeftClicker::MinCps, &Sponge::Settings::LeftClicker::MaxCps, 1, 30);
  }

  bool IsEnabled() { return Sponge::Settings::LeftClicker::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::LeftClicker::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::LeftClicker::Enabled = !Sponge::Settings::LeftClicker::Enabled;
    return Sponge::Settings::LeftClicker::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::LeftClicker::Key; }

private:
  std::string m_name = "Left Clicker";
  std::string m_description = "Automatically spams left mouse clicks at a set speed.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::COMBAT;

  long m_lastClickTime = 0;
  int m_nextCps = 10;
  bool m_shouldDrop = false;
  bool m_shouldSpike = false;

  float m_normalCps = 0.0f;
  float m_lastKurtosisValue = 0.0f;

  bool m_fix = false;
};