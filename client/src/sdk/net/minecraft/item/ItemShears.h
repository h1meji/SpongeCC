#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/item/Item.h"

class ItemShears : public Item
{
public:
  ItemShears() : Item() {}
  ItemShears(jobject instance) : Item(instance) {}
};