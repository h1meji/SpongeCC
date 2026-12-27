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
#include "util/sdlInput.h"

DWORD WINAPI Sponge::ThreadEntry(LPVOID)
{
  // an exception leaving this thread calls std::terminate, which takes the game down with it.
  try
  {
    Initialize();
    MainLoop();
  }
  catch (const std::exception &e)
  {
    LOG_ERROR("Unhandled exception, shutting down: %s", e.what());
  }
  catch (...)
  {
    LOG_ERROR("Unhandled unknown exception, shutting down");
  }
  isRunning = false;

  try
  {
    Shutdown(); // unloads the DLL, does not return
  }
  catch (...)
  {
    // cleanup didn't finish, hooks may still point into this DLL, so stay loaded instead of unloading
    LOG_ERROR("Exception during shutdown, staying loaded to keep the game alive");
  }

  return 0;
}

void Sponge::Initialize()
{
  bool javaReady = Logger::Initialize() && Java::Initialize();

  // This thread never returns to java, so free the local refs made while initializing (every item name, ...)
  Java::LocalFrame frame(javaReady ? Java::env : nullptr, 256);

  if (!javaReady || !SDK::Initialize() || !Gui::Initialize() || !Modules::Initialize())
  {
    LOG_ERROR("%s failed to initialize!", ClientName);
    return;
  }

  SdlInput::Initialize();

  if (!JavaHook::Initialize(Java::vm))
    LOG_WARNING("Java hooks are unavailable");

  LOG_INFO("%s finished initializing!", ClientName);
  isRunning = true;
}

void Sponge::Shutdown()
{
  SdlInput::Shutdown(); // first, the filter lives in this DLL
  Gui::Shutdown();

  auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
  while (Gui::inside_hook > 0 && std::chrono::steady_clock::now() < deadline)
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  std::this_thread::sleep_for(std::chrono::milliseconds(5));

  bool renderIdle = Gui::inside_hook == 0;
  bool hooksIdle = JavaHook::Shutdown();
  if (!renderIdle || !hooksIdle)
  {
    LOG_ERROR("Our code is still running on a game thread, staying loaded");
    if (Java::vm)
      Java::vm->DetachCurrentThread();
    return;
  }

  FrameData::Shutdown();
  ClientCache::Shutdown();
  Modules::Shutdown();
  SDK::Shutdown();
  Java::Shutdown();
  Logger::Shutdown();

  FreeLibraryAndExitThread(hModule, 0);
}

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

// sleep_for rounds up to the system timer step (15.6ms unless something in the process lowered it), which caps the
// loop at ~64 UPS. A high resolution waitable timer sleeps ~1ms precise without changing the timer for the whole process.
static void LoopSleep(HANDLE timer, std::chrono::microseconds duration)
{
  if (timer)
  {
    LARGE_INTEGER dueTime;
    dueTime.QuadPart = -static_cast<LONGLONG>(duration.count() * 10); // relative, in 100ns units
    if (SetWaitableTimer(timer, &dueTime, 0, nullptr, nullptr, FALSE))
    {
      WaitForSingleObject(timer, INFINITE);
      return;
    }
  }

  std::this_thread::sleep_for(duration);
}

void Sponge::MainLoop()
{
  // null before Windows 10 1803, LoopSleep falls back to sleep_for then
  HANDLE sleepTimer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
  if (!sleepTimer)
    LOG_WARNING("High resolution timer unavailable, UPS will be limited by the system timer");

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

    LoopSleep(sleepTimer, std::chrono::milliseconds(5));

    if (GetAsyncKeyState(VK_END) & 0x8000)
    {
      isRunning = false;
      break;
    }

    // This thread never returns to java, so local refs are only freed when we free them. The frame releases every
    // local ref made during this update, anything that has to live longer must be a global ref.
    if (Java::env->PushLocalFrame(256) != 0)
    {
      Java::env->ExceptionClear();
      continue;
    }

    SdlInput::Update();

    ClientCache::Update();
    FrameData::Capture();

    if (ClientCache::isValid)
      Modules::UpdateModules();

    Java::env->PopLocalFrame(nullptr);
  }

  if (sleepTimer)
    CloseHandle(sleepTimer);
}