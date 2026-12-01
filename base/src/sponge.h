#pragma once

#include <windows.h>
#include <atomic>

namespace Sponge
{
  DWORD WINAPI ThreadEntry(LPVOID lpParam);

  void Initialize();
  void Shutdown();

  void MainLoop();

  // Window Settings
  inline HMODULE hModule = nullptr;
  inline std::atomic<bool> isRunning(false);

  // Client Settings
  inline const char *ClientVersion = "0.0.1-base";
  inline const char *ClientName = "SpongeCC";

  // Debug vars
  inline float hudFps = 0.f;
  inline float overlayFps = 0.f;
  inline float ups = 0.f;
}