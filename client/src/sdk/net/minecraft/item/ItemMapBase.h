#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/item/Item.h"

class ItemMapBase : public Item
{
public:
  ItemMapBase() : Item() {}
  ItemMapBase(jobject instance) : Item(instance) {}
};