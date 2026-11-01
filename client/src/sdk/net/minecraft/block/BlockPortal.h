#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockBreakable.h"

class BlockPortal : public BlockBreakable
{
public:
  BlockPortal() : BlockBreakable() {}
  BlockPortal(jobject instance) : BlockBreakable(instance) {}
};