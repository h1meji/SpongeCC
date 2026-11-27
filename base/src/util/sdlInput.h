#pragma once

// Input for clients that run on LWJGL3 + SDL3 (OneClient 1.8.9 uses Pylon's DisplaySdl).
// SDL3 reads the mouse through raw input on its own thread while the cursor is grabbed, so window messages are
// neither seen (the wndProc hook can't block clicks) nor used (SendMessage clicks are ignored). Everything here goes
// through SDL3's own exported functions instead. When SDL3.dll is not loaded, all of it is a no-op.
namespace Sponge::SdlInput
{
  enum class Button
  {
    Left = 1,  // SDL_BUTTON_LEFT
    Right = 3, // SDL_BUTTON_RIGHT
  };

  // Installs the event filter if SDL3 is loaded. Safe to call more than once.
  void Initialize();
  // Re-installs the filter if something replaced it. Cheap, rate limited internally.
  void Update();
  // Restores the filter that was there before ours.
  void Shutdown();

  bool IsActive();

  // Pushes a mouse button event into SDL's queue. Returns false when SDL isn't active, so the caller can fall back to
  // window messages.
  bool SendMouseButton(Button button, bool down);
}
