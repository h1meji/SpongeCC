#pragma once

#include <chrono>
#include <random>

#include <windows.h>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "util/sdlInput.h"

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
        SendButton(true);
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
      SendButton(true);
      SendButton(false);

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
    ImGui::Checkbox("Enabled##lc", &Sponge::Settings::LeftClicker::Enabled);
    ImGui::SliderInt("Min CPS##lc", &Sponge::Settings::LeftClicker::MinCps, 1, Sponge::Settings::LeftClicker::MaxCps, "%d CPS");
    ImGui::SliderInt("Max CPS##lc", &Sponge::Settings::LeftClicker::MaxCps, Sponge::Settings::LeftClicker::MinCps, 30, "%d CPS");
  }

  bool IsEnabled() { return Sponge::Settings::LeftClicker::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::LeftClicker::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::LeftClicker::Enabled = !Sponge::Settings::LeftClicker::Enabled;
    return Sponge::Settings::LeftClicker::Enabled;
  }

  std::string GetName() { return m_name; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::LeftClicker::Key; }

private:
  std::string m_name = "Left Clicker";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::COMBAT;

  long m_lastClickTime = 0;
  int m_nextCps = 10;
  bool m_shouldDrop = false;
  bool m_shouldSpike = false;

  float m_normalCps = 0.0f;
  float m_lastKurtosisValue = 0.0f;

  bool m_fix = false;

  // SDL3 clients (OneClient) ignore window message clicks, they get the click through SDL's event queue instead
  void SendButton(bool down)
  {
    if (Sponge::SdlInput::SendMouseButton(Sponge::SdlInput::Button::Left, down))
      return;

    POINT cursorPos;
    GetCursorPos(&cursorPos);
    if (down)
      SendMessage(Sponge::Gui::windowHandle, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(cursorPos.x, cursorPos.y));
    else
      SendMessage(Sponge::Gui::windowHandle, WM_LBUTTONUP, 0, MAKELPARAM(cursorPos.x, cursorPos.y));
  }
};