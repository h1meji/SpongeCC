#include "sponge.h"
#include "pch.h"

#include "util/logger.h"
#include "gui/gui.h"
#include "java/java.h"
#include "sdk/sdk.h"
#include "modules/modules.h"
#include "sdk/clientCache.h"
#include "util/performance.h"

DWORD WINAPI Sponge::ThreadEntry(LPVOID lpParam)
{
  Initialize();
  MainLoop();
  Shutdown();

  return 0;
}

void Sponge::Initialize()
{
  if (!Logger::Initialize() || !Java::Initialize() || !SDK::Initialize() || !Gui::Initialize() || !Modules::Initialize())
  {
    LOG_ERROR("%s failed to initialize!", ClientName);
    return;
  }

  LOG_INFO("%s finished initializing!", ClientName);
  isRunning = true;
}

void Sponge::Shutdown()
{
  Modules::Shutdown();
  SDK::Shutdown();
  Java::Shutdown();
  Gui::Shutdown();
  Logger::Shutdown();

  FreeLibraryAndExitThread(hModule, 0);
}

void Sponge::MainLoop()
{
  while (isRunning)
  {
    Performance::UpdateCall();

    std::this_thread::sleep_for(std::chrono::milliseconds(5));

    if (GetAsyncKeyState(VK_END) & 0x8000)
    {
      isRunning = false;
      break;
    }

    if (!ClientCache::Validate())
      continue;

    ClientCache::Update();

    Modules::UpdateModules();
  }
}