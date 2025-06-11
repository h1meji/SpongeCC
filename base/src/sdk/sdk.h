#pragma once

#include <memory>

#include "sdk/net/minecraft/client/Minecraft.h"

namespace Sponge::SDK
{
  bool Initialize();
  void Shutdown();

  inline std::unique_ptr<Minecraft> minecraft;
}