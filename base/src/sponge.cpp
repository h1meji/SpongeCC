#include "sponge.h"
#include "pch.h"

#include "util/logger.h"
#include "gui/gui.h"
#include "java/java.h"
#include "sdk/sdk.h"

DWORD WINAPI Sponge::ThreadEntry(LPVOID lpParam)
{
  Initialize();
  MainLoop();
  Shutdown();

  return 0;
}

void Sponge::Initialize()
{
  if (!Logger::Initialize() ||
      !Gui::Initialize() ||
      !Java::Initialize() ||
      !SDK::Initialize())
  {
    LOG_ERROR("%s failed to initialize!", ClientName);
    return;
  }

  LOG_INFO("%s finished initializing!", ClientName);
  isRunning = true;
}

void Sponge::Shutdown()
{
  SDK::Shutdown();
  Java::Shutdown();
  Gui::Shutdown();
  Logger::Shutdown();
  FreeLibraryAndExitThread(hModule, 0);
}

void Sponge::MainLoop()
{
  // LOG_DEBUG("MINECRAFT: %p", Java::mapper->GetClass("Minecraft"));
  // LOG_DEBUG("theMinecraft: %p", Java::mapper->GetFieldID("Minecraft", "theMinecraft").fieldId);
  // LOG_DEBUG("rightClickDelayTimer: %p", Java::mapper->GetFieldID("Minecraft", "rightClickDelayTimer").fieldId);
  // LOG_DEBUG("clickMouse: %p", Java::mapper->GetMethodID("Minecraft", "clickMouse").methodId);

  while (isRunning)
  {
    if (GetAsyncKeyState(VK_END) & 0x8000)
      isRunning = false;

    LOG_INFO("Right Click Delay Timer: %d", SDK::minecraft->GetRightClickDelayTimer());
    SDK::minecraft->SetRightClickDelayTimer(0);

    if (GetAsyncKeyState(VK_XBUTTON2))
    {
      SDK::minecraft->ClickMouse();
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
}