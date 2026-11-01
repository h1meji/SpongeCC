#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/item/ItemMapBase.h"

class ItemEmptyMap : public ItemMapBase
{
public:
  ItemEmptyMap() : ItemMapBase() {}
  ItemEmptyMap(jobject instance) : ItemMapBase(instance) {}
};