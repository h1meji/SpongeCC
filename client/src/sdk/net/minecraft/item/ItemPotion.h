#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/item/Item.h"

class ItemPotion : public Item
{
public:
  ItemPotion() : Item() {}
  ItemPotion(jobject instance) : Item(instance) {}
};