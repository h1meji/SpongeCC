#pragma once

namespace Sponge
{
  namespace Settings
  {
    //
    // Style Settings
    //
    namespace Style
    {
      inline bool lowercase = true;
      inline int window_rounding = 5;
      inline int hud_rounding = 3;
      inline float accent_color[4] = {0.745f, 0.745f, 0.250f, 1.f};
      inline float accent_color2[4] = {0.937f, 0.937f, 0.553f, 1.f};
      inline float background_color[4] = {0.f, 0.f, 0.f, 0.8f};
      inline float hud_background_color[4] = {0.f, 0.f, 0.f, 0.8f};
      inline float text_color[4] = {1.f, 1.f, 1.f, 1.f};
      inline float red_color[4] = {0.976f, 0.388f, 0.388f, 1.f};
      inline float green_color[4] = {0.459f, 0.976f, 0.388f, 1.f};
    }

    //
    // Left Clicker
    //
    namespace LeftClicker
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
      inline int MinCps = 15;
      inline int MaxCps = 20;
    }

    //
    // No Right Click Delay
    //
    namespace NoRightClickDelay
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
    }

    //
    // Player ESP
    //
    namespace PlayerESP
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
      inline bool ShowName = true;
      inline bool ShowHealth = true;
    }

    //
    // Debug HUD
    //
    namespace DebugHUD
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
      inline int MaxGraphSize = 25;
    }

    //
    // Info Dock
    //
    namespace InfoDock
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
      inline bool ShowFPS = true;
      inline bool ShowPing = true;
      inline bool ShowTPS = true;
      inline bool ShowSpeed = true;
      inline bool ShowCoords = true;
      inline bool ShowUsername = true;
      inline bool ShowIRLTime = true;
    }
  }
}