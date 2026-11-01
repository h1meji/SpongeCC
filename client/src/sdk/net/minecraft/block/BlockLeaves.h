#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockLeavesBase.h"

class BlockLeaves : public BlockLeavesBase
{
public:
  BlockLeaves() : BlockLeavesBase() {}
  BlockLeaves(jobject instance) : BlockLeavesBase(instance) {}
};