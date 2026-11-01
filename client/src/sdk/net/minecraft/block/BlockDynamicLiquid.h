#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockLiquid.h"

class BlockDynamicLiquid : public BlockLiquid
{
public:
  BlockDynamicLiquid() : BlockLiquid() {}
  BlockDynamicLiquid(jobject instance) : BlockLiquid(instance) {}
};