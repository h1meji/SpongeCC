#include "sponge.h"
#include "pch.h"

#include "util/logger.h"
#include "gui/gui.h"
#include "java/java.h"
#include "java/hook/javaHook.h"
#include "sdk/sdk.h"
#include "modules/modules.h"
#include "sdk/clientCache.h"
#include "sdk/frameData.h"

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

  // Optional: the client still works without Java hooks
  if (!JavaHook::Initialize(Java::vm))
    LOG_WARNING("Java hooks are unavailable");

  LOG_INFO("%s finished initializing!", ClientName);
  isRunning = true;
}

void Sponge::Shutdown()
{
  FrameData::Shutdown();
  // Restore every hooked class before our natives disappear with the DLL
  JavaHook::Shutdown();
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
    static auto lastTime = std::chrono::high_resolution_clock::now();
    static uint32_t frames = 0;
    frames++;
    auto now = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = now - lastTime;
    if (elapsed.count() >= 1.0)
    {
      Sponge::ups = frames / static_cast<float>(elapsed.count());
      frames = 0;
      lastTime = now;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(5));

    if (GetAsyncKeyState(VK_END) & 0x8000)
    {
      isRunning = false;
      break;
    }

    if (!ClientCache::Validate())
      continue;

    ClientCache::Update();
    FrameData::Capture();

    Modules::UpdateModules();
  }
}