#include "sdk.h"
#include "pch.h"

bool Sponge::SDK::Initialize()
{
  minecraft = std::make_unique<Minecraft>();

  return true;
}

void Sponge::SDK::Shutdown()
{
}