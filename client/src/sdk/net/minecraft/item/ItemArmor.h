#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/item/Item.h"

class ItemArmor : public Item
{
public:
  ItemArmor() : Item() {}
  ItemArmor(jobject instance) : Item(instance) {}
};