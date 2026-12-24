#include "util/sdlInput.h"
#include "pch.h"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>

#include <windows.h>

#include "gui/gui.h"
#include "util/logger.h"

namespace
{
  // Minimal SDL3 declarations, layouts from SDL_events.h (SDL 3.2+).
  constexpr uint32_t SDL_EVENT_MOUSE_MOTION = 0x400;
  constexpr uint32_t SDL_EVENT_MOUSE_BUTTON_DOWN = 0x401;
  constexpr uint32_t SDL_EVENT_MOUSE_BUTTON_UP = 0x402;
  constexpr uint32_t SDL_EVENT_MOUSE_WHEEL = 0x403;

  struct SDL_MouseMotionEvent
  {
    uint32_t type;
    uint32_t reserved;
    uint64_t timestamp;
    uint32_t windowID;
    uint32_t which;
    uint32_t state;
    float x, y;
    float xrel, yrel;
  };

  struct SDL_MouseButtonEvent
  {
    uint32_t type;
    uint32_t reserved;
    uint64_t timestamp;
    uint32_t windowID;
    uint32_t which;
    uint8_t button;
    bool down;
    uint8_t clicks;
    uint8_t padding;
    float x, y;
  };

  // Wheel and every other mouse event share this header
  struct SDL_MouseCommon
  {
    uint32_t type;
    uint32_t reserved;
    uint64_t timestamp;
    uint32_t windowID;
  };

  union SDL_Event
  {
    uint32_t type;
    SDL_MouseCommon mouse;
    SDL_MouseMotionEvent motion;
    SDL_MouseButtonEvent button;
    uint8_t padding[128];
  };
  static_assert(sizeof(SDL_Event) == 128, "SDL_Event must be 128 bytes");
  static_assert(offsetof(SDL_MouseButtonEvent, x) == 28 && offsetof(SDL_MouseMotionEvent, x) == 28, "SDL3 layout");

  using SDL_EventFilter = bool(__cdecl *)(void *userdata, SDL_Event *event);
  using PFN_SDL_PushEvent = bool(__cdecl *)(SDL_Event *event);
  using PFN_SDL_SetEventFilter = void(__cdecl *)(SDL_EventFilter filter, void *userdata);
  using PFN_SDL_GetEventFilter = bool(__cdecl *)(SDL_EventFilter *filter, void **userdata);
  using PFN_SDL_GetTicksNS = uint64_t(__cdecl *)();

  PFN_SDL_PushEvent pSDL_PushEvent = nullptr;
  PFN_SDL_SetEventFilter pSDL_SetEventFilter = nullptr;
  PFN_SDL_GetEventFilter pSDL_GetEventFilter = nullptr;
  PFN_SDL_GetTicksNS pSDL_GetTicksNS = nullptr;

  std::atomic<bool> active{false};
  std::atomic<SDL_EventFilter> prevFilter{nullptr};
  std::atomic<void *> prevUserdata{nullptr};

  // Last window/position seen on a real mouse event, used for the events we push
  std::atomic<uint32_t> lastWindowId{0};
  std::atomic<float> lastX{0.f};
  std::atomic<float> lastY{0.f};

  std::chrono::steady_clock::time_point lastCheck;

  // Runs on whatever thread pushes the event (SDL's raw input thread, the game thread, or ours). SDL holds its event
  // watcher lock while calling it, the same lock SDL_SetEventFilter takes.
  bool __cdecl Filter(void *, SDL_Event *event)
  {
    uint32_t type = event->type;
    if (type >= SDL_EVENT_MOUSE_MOTION && type <= SDL_EVENT_MOUSE_WHEEL)
    {
      if (event->mouse.windowID != 0)
        lastWindowId = event->mouse.windowID;

      if (type == SDL_EVENT_MOUSE_MOTION)
      {
        lastX = event->motion.x;
        lastY = event->motion.y;
      }

      // Swallow mouse input while the menu is open. Button-up still goes through, so a button that was held when the
      // menu opened doesn't stay stuck down in the game.
      if (Sponge::Gui::menuOpen && type != SDL_EVENT_MOUSE_BUTTON_UP)
        return false;
    }

    SDL_EventFilter prev = prevFilter.load();
    if (prev)
      return prev(prevUserdata.load(), event);
    return true;
  }

  bool ResolveFunctions()
  {
    HMODULE sdl = GetModuleHandleA("SDL3.dll");
    if (!sdl)
      return false;

    pSDL_PushEvent = reinterpret_cast<PFN_SDL_PushEvent>(reinterpret_cast<void *>(GetProcAddress(sdl, "SDL_PushEvent")));
    pSDL_SetEventFilter = reinterpret_cast<PFN_SDL_SetEventFilter>(reinterpret_cast<void *>(GetProcAddress(sdl, "SDL_SetEventFilter")));
    pSDL_GetEventFilter = reinterpret_cast<PFN_SDL_GetEventFilter>(reinterpret_cast<void *>(GetProcAddress(sdl, "SDL_GetEventFilter")));
    pSDL_GetTicksNS = reinterpret_cast<PFN_SDL_GetTicksNS>(reinterpret_cast<void *>(GetProcAddress(sdl, "SDL_GetTicksNS")));

    return pSDL_PushEvent && pSDL_SetEventFilter && pSDL_GetEventFilter;
  }

  // Puts our filter in front of whatever filter is currently set
  void InstallFilter()
  {
    SDL_EventFilter current = nullptr;
    void *currentUserdata = nullptr;
    pSDL_GetEventFilter(&current, &currentUserdata);

    if (current == Filter)
      return;

    prevFilter = current;
    prevUserdata = currentUserdata;
    pSDL_SetEventFilter(Filter, nullptr);

    LOG_INFO("SDL3 event filter installed (previous filter: %p)", (void *)current);
  }
}

void Sponge::SdlInput::Initialize()
{
  if (active)
    return;

  if (!ResolveFunctions())
    return;

  InstallFilter();
  lastCheck = std::chrono::steady_clock::now();
  active = true;
  LOG_INFO("SDL3 detected, using SDL input");
}

void Sponge::SdlInput::Update()
{
  if (!active)
    return;

  auto now = std::chrono::steady_clock::now();
  if (now - lastCheck < std::chrono::seconds(1))
    return;
  lastCheck = now;

  InstallFilter();
}

void Sponge::SdlInput::Shutdown()
{
  if (!active)
    return;
  active = false;

  SDL_EventFilter current = nullptr;
  void *currentUserdata = nullptr;
  pSDL_GetEventFilter(&current, &currentUserdata);

  // Only put the old one back if ours is still the one installed, otherwise we'd remove someone else's
  if (current == Filter)
    pSDL_SetEventFilter(prevFilter.load(), prevUserdata.load());
  else
    LOG_WARNING("SDL3 event filter was replaced by someone else, leaving it as is");

  prevFilter = nullptr;
  prevUserdata = nullptr;
  LOG_INFO("SDL3 event filter removed");
}

bool Sponge::SdlInput::IsActive()
{
  return active;
}

bool Sponge::SdlInput::SendMouseButton(Button button, bool down)
{
  if (!active)
    return false;

  SDL_Event event{};
  event.button.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
  event.button.timestamp = pSDL_GetTicksNS ? pSDL_GetTicksNS() : 0;
  event.button.windowID = lastWindowId;
  event.button.which = 0;
  event.button.button = static_cast<uint8_t>(button);
  event.button.down = down;
  event.button.clicks = 1;
  event.button.x = lastX;
  event.button.y = lastY;

  // Returns false when a filter dropped it (menu open), that is still "handled" so no window message fallback
  pSDL_PushEvent(&event);
  return true;
}
