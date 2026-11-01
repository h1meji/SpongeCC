#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/item/Item.h"

class ItemBow : public Item
{
public:
  ItemBow() : Item() {}
  ItemBow(jobject instance) : Item(instance) {}
};