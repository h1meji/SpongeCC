#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockBush.h"

class BlockFlower : public BlockBush
{
public:
  BlockFlower() : BlockBush() {}
  BlockFlower(jobject instance) : BlockBush(instance) {}
};