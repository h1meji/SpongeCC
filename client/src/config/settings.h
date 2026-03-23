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
      inline bool Lowercase = true;
      inline int WindowRounding = 5;
      inline int HudRounding = 3;
      inline float AccentColor[4] = {0.471f, 0.282f, 0.667f, 1.f};
      inline float AccentColor2[4] = {0.627f, 0.478f, 0.78f, 1.f};
      inline float BackgroundColor[4] = {0.f, 0.f, 0.f, 0.8f};
      inline float HudBackgroundColor[4] = {0.f, 0.f, 0.f, 0.8f};
      inline float TextColor[4] = {1.f, 1.f, 1.f, 1.f};
      inline float RedColor[4] = {0.976f, 0.388f, 0.388f, 1.f};
      inline float GreenColor[4] = {0.459f, 0.976f, 0.388f, 1.f};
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
      inline int BoxType = 0; 
      inline const char* BoxTypeList[2]{ "Dynamic 2D Box", "3D Box" };
      inline float LineColor[4] = {1.f, 1.f, 1.f, 1.f};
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