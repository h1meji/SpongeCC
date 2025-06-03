#include "sponge.h"
#include "pch.h"

#include "util/logger.h"

DWORD WINAPI Sponge::ThreadEntry(LPVOID lpParam)
{
  Sponge::Initialize();
  Sponge::MainLoop();
  Sponge::Shutdown();
  return 0;
}

void Sponge::Initialize()
{
  Logger::Initialize();
  LOG_INFO("Logger initialized");

  LOG_INFO("%s finished initializing!", Sponge::ClientName);
  isRunning = true;
}

void Sponge::Shutdown()
{
  Logger::Shutdown();
  FreeLibraryAndExitThread(Sponge::hModule, 0);
}

void Sponge::MainLoop()
{
  while (isRunning)
  {
    if (GetAsyncKeyState(VK_END) & 0x8000)
      isRunning = false;

    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
}