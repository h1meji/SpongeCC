#pragma once

#include <windows.h>

namespace Sponge
{
  DWORD WINAPI ThreadEntry(LPVOID lpParam);

  void Initialize();
  void Shutdown();

  void MainLoop();

  // Window Settings
  inline HMODULE hModule = nullptr;
  inline bool isRunning = false;

  // Client Settings
  inline const char *ClientVersion = "0.1.0-dev.001";
  inline const char *ClientName = "SpongeCC";

  // Debug vars
  inline float hudFps = 0.f;
  inline float overlayFps = 0.f;
  inline float ups = 0.f;
}