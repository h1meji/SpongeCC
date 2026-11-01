#include "sponge.h"
#include "pch.h"

#include "util/logger.h"
#include "gui/gui.h"
#include "java/java.h"
#include "java/hook/javaHook.h"
#include "sdk/sdk.h"
#include "modules/modules.h"
#include "sdk/clientCache.h"
#include "config/config.h"
#include "sdk/frameData.h"
#include "util/performance.h"
#include "notification/notification.h"

#include "sdk/net/minecraft/init/Items.h"
#include "sdk/net/minecraft/init/Blocks.h"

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

  Config::CaptureDefaults();

  if (!JavaHook::Initialize(Java::vm))
    LOG_WARNING("Java hooks are unavailable, some features may not work properly!");

  LOG_INFO("%s finished initializing!", ClientName);
  isRunning = true;

  for (Item item : Items::GetAllItems())
    LOG_DEBUG("%s", item.GetLocalizedName().c_str());
  
  for (Block block : Blocks::GetAllBlocks())
    LOG_DEBUG("%s", block.GetLocalizedName().c_str());
}

void Sponge::Shutdown()
{
  FrameData::Shutdown();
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
    if (!Performance::UpdateCall())
      Notification::AddNotification("UPS HAS BEEN LOW FOR A LONG TIME, CLIENT IS NOT WORKING OPTIMALLY. REINJECT WHEN POSSIBLE!", ImVec4(1.f, 0.f, 0.f, 1.f), 11.f);

    std::this_thread::sleep_for(std::chrono::milliseconds(5));

    if (GetAsyncKeyState(VK_END) & 0x8000)
    {
      Gui::MoveCursorToCenter(true);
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