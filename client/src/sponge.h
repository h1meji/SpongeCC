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
  inline const char *ClientVersion = "0.1.0-dev.006";
  inline const char *ClientName = "SpongeCC";
}