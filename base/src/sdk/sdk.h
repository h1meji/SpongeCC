#pragma once

#include <memory>

#include "sdk/net/minecraft/client/Minecraft.h"

namespace Sponge::SDK
{
  void Initialize();
  void Shutdown();

  inline std::unique_ptr<Minecraft> minecraft;
}