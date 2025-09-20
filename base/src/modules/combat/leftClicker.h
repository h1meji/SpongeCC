#pragma once

#include <chrono>
#include <random>

#include <windows.h>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"

class LeftClicker : public ModuleBase
{
public:
  void Update()
  {
    if (Sponge::ClientCache::isInGui || Sponge::Gui::menuOpen)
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

    long milli = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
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
      std::uniform_int_distribution<> distrib(m_minCps, m_maxCps);
      m_nextCps = distrib(gen);
    }
  }

  void RenderOverlay() {};
  void RenderHud() {};
  void RenderMenu()
  {
    ImGui::Checkbox("Enabled##lc", &this->enabled);
    ImGui::SliderInt("Min CPS##lc", &m_minCps, 1, m_maxCps, "%d CPS");
    ImGui::SliderInt("Max CPS##lc", &m_maxCps, m_minCps, 30, "%d CPS");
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
  std::string m_name = "Left Clicker";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::COMBAT;

  bool enabled = true;
  int key = 0x0;

  int m_minCps = 15;
  int m_maxCps = 20;

  long m_lastClickTime = 0;
  int m_nextCps = 10;
  bool m_shouldDrop = false;
  bool m_shouldSpike = false;

  float m_normalCps = 0.0f;
  float m_lastKurtosisValue = 0.0f;

  bool m_fix = false;
};