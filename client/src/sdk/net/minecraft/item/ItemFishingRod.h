#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/item/Item.h"

class ItemFishingRod : public Item
{
public:
  ItemFishingRod() : Item() {}
  ItemFishingRod(jobject instance) : Item(instance) {}
};