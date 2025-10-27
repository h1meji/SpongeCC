#include "sdk.h"
#include "pch.h"

bool Sponge::SDK::Initialize()
{
  minecraft = std::make_unique<Minecraft>();
  activeRenderInfo = std::make_unique<ActiveRenderInfo>();

  return true;
}

void Sponge::SDK::Shutdown()
{
}