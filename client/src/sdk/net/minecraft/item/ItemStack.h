#pragma once

#include <jni/jni.h>

#include "java/java.h"

#include "sdk/net/minecraft/item/Item.h"

class ItemStack
{
public:
  ItemStack() {}
  ItemStack(jobject instance) : m_instance(instance)
  {
  }

  ~ItemStack()
  {
  }

  jobject GetInstance() { return m_instance; }

  Item GetItem()
  {
    if (this->GetInstance() == nullptr)
      return Item();

    CMethodID getItemM = Sponge::Java::mapper->GetMethodID("ItemStack", "getItem");
    return Item(Sponge::Java::mapper->CallMethod<jobject>(getItemM, this->GetInstance()));
  }

private:
  jobject m_instance = nullptr;
};