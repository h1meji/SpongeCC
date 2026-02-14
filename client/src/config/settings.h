#pragma once

namespace Sponge
{
  namespace Settings
  {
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
  }
}