#pragma once

#include <memory>

#include "sdk/net/minecraft/client/Minecraft.h"
#include "sdk/net/minecraft/client/renderer/ActiveRenderInfo.h"

namespace Sponge::SDK
{
  bool Initialize();
  void Shutdown();

  inline std::unique_ptr<Minecraft> minecraft;
  inline std::unique_ptr<ActiveRenderInfo> activeRenderInfo;
}