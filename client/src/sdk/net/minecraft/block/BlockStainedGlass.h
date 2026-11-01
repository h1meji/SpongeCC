#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockBreakable.h"

class BlockStainedGlass : public BlockBreakable
{
public:
  BlockStainedGlass() : BlockBreakable() {}
  BlockStainedGlass(jobject instance) : BlockBreakable(instance) {}
};