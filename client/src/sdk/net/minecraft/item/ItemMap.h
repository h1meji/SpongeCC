#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/item/ItemMapBase.h"

class ItemMap : public ItemMapBase
{
public:
  ItemMap() : ItemMapBase() {}
  ItemMap(jobject instance) : ItemMapBase(instance) {}
};