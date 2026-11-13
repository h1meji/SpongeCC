#pragma once

#include <jni/jni.h>
#include <vector>

#include "java/java.h"
#include "util/geometry.h"
#include "sdk/java/lang/String.h"

#include "sdk/net/minecraft/item/ItemStack.h"
#include "sdk/java/util/Array.h"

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

  std::vector<ItemStack> GetMainInventory()
  {
    if (this->GetInstance() == nullptr)
      return std::vector<ItemStack>();

    CFieldID mainInventoryId = Sponge::Java::mapper->GetFieldID("InventoryPlayer", "mainInventory");
    jobject mainInventory = Sponge::Java::mapper->GetField<jobject>(mainInventoryId, this->GetInstance());
    Array array = Array(mainInventory);
    std::vector<ItemStack> items = array.ToVector<ItemStack>();

    return items;
  }

  std::vector<ItemStack> GetArmorInventory()
  {
    if (this->GetInstance() == nullptr)
      return std::vector<ItemStack>();

    CFieldID armorInventoryId = Sponge::Java::mapper->GetFieldID("InventoryPlayer", "armorInventory");
    jobject armorInventory = Sponge::Java::mapper->GetField<jobject>(armorInventoryId, this->GetInstance());
    Array array = Array(armorInventory);
    std::vector<ItemStack> items = array.ToVector<ItemStack>();

    return items;
  }

  ItemStack GetCurrentItem()
  {
    if (this->GetInstance() == nullptr)
      return ItemStack();

    CMethodID getCurrentItemM = Sponge::Java::mapper->GetMethodID("InventoryPlayer", "getCurrentItem");
    return ItemStack(Sponge::Java::mapper->CallMethod<jobject>(getCurrentItemM, this->GetInstance()));
  }

  void SetCurrentItem(int index)
  {
    if (this->GetInstance() == nullptr)
      return;

    CFieldID currentItemId = Sponge::Java::mapper->GetFieldID("InventoryPlayer", "currentItem");
    Sponge::Java::mapper->SetField<int>(currentItemId, index, this->GetInstance());
  }

protected:
  jobject m_instance = nullptr;
};