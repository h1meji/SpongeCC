#pragma once

#include <jni/jni.h>
#include <vector>

#include "java/java.h"
#include "util/geometry.h"
#include "sdk/java/lang/String.h"

#include "sdk/net/minecraft/item/ItemStack.h"

class InventoryPlayer
{
public:
  InventoryPlayer() {}
  InventoryPlayer(jobject instance) : m_instance(instance)
  {
  }

  ~InventoryPlayer()
  {
  }

  jobject GetInstance() { return m_instance; }

  // std::vector<ItemStack> GetMainInventory()
  // {
  // }

  // std::vector<ItemStack> GetArmorInventory()
  // {
  // }

  ItemStack GetCurrentItem()
  {
    if (this->GetInstance() == nullptr)
      return ItemStack();

    CMethodID getCurrentItemM = Sponge::Java::mapper->GetMethodID("InventoryPlayer", "getCurrentItem");
    return ItemStack(Sponge::Java::mapper->CallMethod<jobject>(getCurrentItemM, this->GetInstance()));
  }

protected:
  jobject m_instance;
};