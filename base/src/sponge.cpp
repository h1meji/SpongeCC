#include "sponge.h"
#include "pch.h"

#include "util/logger.h"
#include "gui/gui.h"
#include "java/java.h"

DWORD WINAPI Sponge::ThreadEntry(LPVOID lpParam)
{
  Initialize();
  MainLoop();
  Shutdown();

  return 0;
}

void Sponge::Initialize()
{
  Logger::Initialize();
  Gui::Initialize();
  Java::Initialize();

  LOG_INFO("%s finished initializing!", ClientName);
  isRunning = true;
}

void Sponge::Shutdown()
{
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

  CFieldID theMinecraftF = Java::mapper->GetFieldID("Minecraft", "theMinecraft");
  jobject theMinecraft = Java::mapper->GetField<jobject>(theMinecraftF, nullptr);

  CFieldID rightClickDelayTimerF = Java::mapper->GetFieldID("Minecraft", "rightClickDelayTimer");
  CMethodID clickMouseM = Java::mapper->GetMethodID("Minecraft", "clickMouse");

  while (isRunning)
  {
    if (GetAsyncKeyState(VK_END) & 0x8000)
      isRunning = false;

    LOG_INFO("Right Click Delay Timer: %d", Java::mapper->GetField<int>(rightClickDelayTimerF, theMinecraft));
    Java::mapper->SetField<int>(rightClickDelayTimerF, 0, theMinecraft);

    if (GetAsyncKeyState(VK_XBUTTON2))
    {
      Java::mapper->CallMethod<void>(clickMouseM, theMinecraft);
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
}