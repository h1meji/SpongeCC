#pragma once

#include <windows.h>
#include <psapi.h>
#include <d3dkmthk.h>

namespace Performance
{
  inline float GetRamGB()
  {
    MEMORYSTATUSEX mem;
    mem.dwLength = sizeof(mem);
    GlobalMemoryStatusEx(&mem);

    return mem.dwMemoryLoad;
  }

  inline double GetCpuPercent()
  {
    static double prevPercent;
    static FILETIME prevIdle, prevKernel, prevUser;

    FILETIME idle, kernel, user;
    GetSystemTimes(&idle, &kernel, &user);

    if (prevIdle.dwLowDateTime == 0)
    {
      prevIdle = idle;
      prevKernel = kernel;
      prevUser = user;
      return 0.0;
    }

    ULONGLONG idleDiff =
        (idle.dwLowDateTime - prevIdle.dwLowDateTime) +
        ((ULONGLONG)(idle.dwHighDateTime - prevIdle.dwHighDateTime) << 32);

    ULONGLONG kernelDiff =
        (kernel.dwLowDateTime - prevKernel.dwLowDateTime) +
        ((ULONGLONG)(kernel.dwHighDateTime - prevKernel.dwHighDateTime) << 32);

    ULONGLONG userDiff =
        (user.dwLowDateTime - prevUser.dwLowDateTime) +
        ((ULONGLONG)(user.dwHighDateTime - prevUser.dwHighDateTime) << 32);

    ULONGLONG total = kernelDiff + userDiff;

    prevIdle = idle;
    prevKernel = kernel;
    prevUser = user;

    double cpuPercent = ((total - idleDiff) * 100.0 / total) * 10.0;
    cpuPercent = cpuPercent < 100.0 ? cpuPercent : prevPercent;
    prevPercent = cpuPercent;

    return cpuPercent;
  }

  inline float hudFps;
  inline float overlayFps;
  inline float ups;
  inline float cpu;
  // inline float gpu;
  inline float ram;

  inline void OverlayCall()
  {
    static auto lastTime = std::chrono::high_resolution_clock::now();
    static uint32_t frames = 0;
    frames++;
    auto now = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = now - lastTime;
    if (elapsed.count() >= 1.0)
    {
      overlayFps = frames / static_cast<float>(elapsed.count());
      frames = 0;
      lastTime = now;
    }
  }

  inline void HudCall()
  {
    static auto lastTime = std::chrono::high_resolution_clock::now();
    static uint32_t frames = 0;
    frames++;
    auto now = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = now - lastTime;
    if (elapsed.count() >= 1.0)
    {
      hudFps = frames / static_cast<float>(elapsed.count());
      frames = 0;
      lastTime = now;
    }
  }

  inline bool UpdateCall()
  {
    constexpr float LOW_UPS_THRESHOLD = 20.f;
    constexpr double REQUIRED_BAD_TIME = 10.0;

    static auto lastTime = std::chrono::high_resolution_clock::now();
    static auto lastCheckTime = lastTime;

    static uint32_t frames = 0;
    static double lowUpsDuration = 0.0;

    frames++;

    auto now = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = now - lastTime;

    if (elapsed.count() >= 1.0)
    {
      ups = frames / static_cast<float>(elapsed.count());
      frames = 0;
      lastTime = now;

      std::chrono::duration<double> checkElapsed = now - lastCheckTime;
      lastCheckTime = now;

      if (ups < LOW_UPS_THRESHOLD)
      {
        lowUpsDuration += checkElapsed.count();
      }
      else
      {
        lowUpsDuration = 0.0; // reset if UPS recovers
      }
    }

    if (lowUpsDuration >= REQUIRED_BAD_TIME)
    {
      lowUpsDuration = 0.0;
      return false;
    }

    return true;
  }
};