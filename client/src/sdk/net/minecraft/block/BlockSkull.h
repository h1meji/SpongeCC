#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockContainer.h"

class BlockSkull : public BlockContainer
{
public:
  BlockSkull() : BlockContainer() {}
  BlockSkull(jobject instance) : BlockContainer(instance) {}
};