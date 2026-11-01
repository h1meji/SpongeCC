#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/entity/EntityLivingBase.h"
#include "sdk/net/minecraft/entity/player/InventoryPlayer.h"

class EntityPlayer : public EntityLivingBase
{
public:
  EntityPlayer() : EntityLivingBase() {}
  EntityPlayer(jobject instance) : EntityLivingBase(instance) {}

  InventoryPlayer GetInventoryPlayer()
  {
    if (this->GetInstance() == nullptr)
      return InventoryPlayer();

    CFieldID inventoryF = Sponge::Java::mapper->GetFieldID("EntityPlayer", "inventory");
    return InventoryPlayer(Sponge::Java::mapper->GetField<jobject>(inventoryF, this->GetInstance()));
  }
};