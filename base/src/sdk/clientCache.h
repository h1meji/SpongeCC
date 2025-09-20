#pragma once

#include "sdk/sdk.h"

namespace Sponge::ClientCache
{
  inline bool isInGui = false;
  inline bool isInInventory = false;
  inline bool isLookingAtBlock = false;

  inline bool Validate()
  {
    return SDK::minecraft->GetInstance() != nullptr;
  }

  inline void Update()
  {
    if (!Validate())
      return;

    isInGui = SDK::minecraft->IsInGui();
    isInInventory = SDK::minecraft->IsInInventory();
    isLookingAtBlock = SDK::minecraft->GetMovingObjectPosition().IsTypeOfBlock();
  }
}