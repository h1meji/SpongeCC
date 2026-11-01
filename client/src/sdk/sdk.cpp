#include "sdk.h"
#include "pch.h"

#include "sdk/net/minecraft/init/Items.h"

bool Sponge::SDK::Initialize()
{
  minecraft = std::make_unique<Minecraft>();
  activeRenderInfo = std::make_unique<ActiveRenderInfo>();

  // Initialize stuff
  Items();

  return true;
}

void Sponge::SDK::Shutdown()
{
}