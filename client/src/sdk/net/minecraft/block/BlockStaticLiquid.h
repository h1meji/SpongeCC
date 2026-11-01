#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockLiquid.h"

class BlockStaticLiquid : public BlockLiquid
{
public:
  BlockStaticLiquid() : BlockLiquid() {}
  BlockStaticLiquid(jobject instance) : BlockLiquid(instance) {}
};