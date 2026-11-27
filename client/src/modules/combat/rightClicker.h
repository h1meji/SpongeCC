#pragma once

#include <chrono>
#include <random>

#include <windows.h>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "util/strings.h"
#include "config/settings.h"
#include "gui/components.h"
#include "util/sdlInput.h"

class RightClicker : public ModuleBase
{
public:
  void Update()
  {
    if (!Sponge::ClientCache::isInGame || Sponge::Gui::menuOpen)
      return;

    if (Sponge::ClientCache::isInGui && !(Sponge::Settings::RightClicker::AllowInInventory && Sponge::ClientCache::isInInventory))
      return;
    if (Sponge::Settings::RightClicker::BlockOnly && !Strings::ContainsIgnoreCase(Sponge::ClientCache::handItem.GetItem().GetUnlocalizedName().c_str(), "tile"))
      return;

    if (m_nextCps < 1) m_nextCps = 1;

    long milli = static_cast<long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
    if (m_lastClickTime == 0)
      m_lastClickTime = milli;
    if ((milli - m_lastClickTime) < (1000 / m_nextCps))
      return;

    std::random_device rd;
    std::mt19937 gen(rd());
    if (Sponge::Settings::RightClicker::AdvancedMode && Sponge::Settings::RightClicker::DropChance > 0.f)
    {
      std::uniform_real_distribution<> dropDist(0.0, 100.0);
      m_shouldDrop = dropDist(gen) < Sponge::Settings::RightClicker::DropChance;
    }
    else
    {
      m_shouldDrop = false;
    }

    if (Sponge::Settings::RightClicker::AdvancedMode && Sponge::Settings::RightClicker::SpikeChance > 0.f)
    {
      std::uniform_real_distribution<> spikeDist(0.0, 100.0);
      m_shouldSpike = spikeDist(gen) < Sponge::Settings::RightClicker::SpikeChance;
    }
    else
    {
      m_shouldSpike = false;
    }

    if (GetAsyncKeyState(VK_RBUTTON) & 0x8000)
    {
      if (m_shouldDrop)
      {
        m_lastClickTime = milli;
        return;
      }

      // SDL3 clients (OneClient) ignore window message clicks, they get the click through SDL's event queue instead
      if (Sponge::SdlInput::IsActive())
      {
        Sponge::SdlInput::SendMouseButton(Sponge::SdlInput::Button::Right, true);
        Sponge::SdlInput::SendMouseButton(Sponge::SdlInput::Button::Right, false);
      }
      else
      {
        POINT pos_cursor;
        GetCursorPos(&pos_cursor);
        SendMessage(Sponge::Gui::windowHandle, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(pos_cursor.x, pos_cursor.y));
        SendMessage(Sponge::Gui::windowHandle, WM_RBUTTONUP, 0, MAKELPARAM(pos_cursor.x, pos_cursor.y));
      }

      m_lastClickTime = milli;

      float multiplier = Sponge::ClientCache::isInInventory ? Sponge::Settings::RightClicker::InventoryMultiplier : 1.0f;
      float minCps = Sponge::Settings::RightClicker::MinCps * multiplier;
      float maxCps = Sponge::Settings::RightClicker::MaxCps * multiplier;
      if (maxCps < minCps) maxCps = minCps;

      if (Sponge::Settings::RightClicker::AdvancedMode)
      {
        if (m_shouldSpike)
          maxCps = (std::min)(maxCps * Sponge::Settings::RightClicker::SpikeMultiplier, 25.0f);
        if (maxCps < minCps) maxCps = minCps;

        if (Sponge::Settings::RightClicker::Kurtosis > 0.f)
        {
          float meanCps = (minCps + maxCps) / 2.f;
          if (m_normalCps == 0.f || std::abs(Sponge::Settings::RightClicker::Kurtosis - m_lastKurtosisValue) > .1f)
          {
            std::normal_distribution<float> normalDist(meanCps, (maxCps - minCps) / (4.0f + Sponge::Settings::RightClicker::Kurtosis * 2.0f));
            m_normalCps = normalDist(gen);
            m_lastKurtosisValue = Sponge::Settings::RightClicker::Kurtosis;
          }

          std::normal_distribution<float> walkDist(0.0f, 0.5f);
          m_normalCps += walkDist(gen);

          m_normalCps = std::max<float>(minCps, std::min<float>(maxCps, m_normalCps));
          m_nextCps = static_cast<int>(m_normalCps);
        }
        else
        {
          std::uniform_int_distribution<> distrib(minCps, maxCps);
          m_nextCps = distrib(gen);
        }

        if (Sponge::Settings::RightClicker::BurstEnabled)
        {
          std::uniform_real_distribution<> burstChanceDist(0.0, 100.0);
          if (burstChanceDist(gen) < Sponge::Settings::RightClicker::BurstChance)
          {
            float meanCps = (Sponge::Settings::RightClicker::MinCps + Sponge::Settings::RightClicker::MaxCps) / 2.f;
            m_nextCps = static_cast<int>(meanCps * multiplier);
          }
        }
      }
      else
      {
        std::uniform_int_distribution<> distrib(minCps, maxCps);
        m_nextCps = distrib(gen);
      }
    }
  }

  void RenderOverlay() {};
  void RenderHud() {};
  void RenderMenu()
  {
    Sponge::Gui::Components::RangeInt("CPS", &Sponge::Settings::RightClicker::MinCps, &Sponge::Settings::RightClicker::MaxCps, 1, 30);

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::Checkbox("Blocks Only", &Sponge::Settings::RightClicker::BlockOnly);
    Sponge::Gui::Components::Checkbox("Allow In Inventory", &Sponge::Settings::RightClicker::AllowInInventory);
    if (Sponge::Settings::RightClicker::AllowInInventory)
    {
      Sponge::Gui::Components::SliderFloat("Inventory Multiplier", &Sponge::Settings::RightClicker::InventoryMultiplier, 1.f, 10.f);
    }

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::Checkbox("Advanced Mode", &Sponge::Settings::RightClicker::AdvancedMode);
    if (Sponge::Settings::RightClicker::AdvancedMode)
    {
      Sponge::Gui::Components::SliderFloat("Drop Chance", &Sponge::Settings::RightClicker::DropChance, 0.f, 20.f);
      Sponge::Gui::Components::SliderFloat("Spike Chance", &Sponge::Settings::RightClicker::SpikeChance, 0.f, 30.f);
      if (Sponge::Settings::RightClicker::SpikeChance > 0.f)
      {
        Sponge::Gui::Components::SliderFloat("Spike Multiplier", &Sponge::Settings::RightClicker::SpikeMultiplier, 0.f, 3.f);
      }
      Sponge::Gui::Components::SliderFloat("Kurtosis", &Sponge::Settings::RightClicker::Kurtosis, 0.f, 5.f);
      Sponge::Gui::Components::Checkbox("Burst Pattern", &Sponge::Settings::RightClicker::BurstEnabled);
      if (Sponge::Settings::RightClicker::BurstEnabled)
      {
        Sponge::Gui::Components::SliderFloat("Burst Chance", &Sponge::Settings::RightClicker::BurstChance, 5.f, 40.f);
      }
    }
  }

  bool IsEnabled() { return Sponge::Settings::RightClicker::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::RightClicker::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::RightClicker::Enabled = !Sponge::Settings::RightClicker::Enabled;
    return Sponge::Settings::RightClicker::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::RightClicker::Key; }
  int *GetKeyPtr() { return &Sponge::Settings::RightClicker::Key; }

private:
  std::string m_name = "Right Clicker";
  std::string m_description = "Automatically spams right mouse clicks at a set speed.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::COMBAT;

  long m_lastClickTime = 0;
  int m_nextCps = 10;
  bool m_shouldDrop = false;
  bool m_shouldSpike = false;

  float m_normalCps = 0.0f;
  float m_lastKurtosisValue = 0.0f;
};