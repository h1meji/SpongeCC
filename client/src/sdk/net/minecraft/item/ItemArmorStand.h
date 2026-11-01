#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/item/Item.h"

class ItemArmorStand : public Item
{
public:
  ItemArmorStand() : Item() {}
  ItemArmorStand(jobject instance) : Item(instance) {}
};