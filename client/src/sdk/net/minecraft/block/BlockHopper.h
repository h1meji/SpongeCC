#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockContainer.h"

class BlockHopper : public BlockContainer
{
public:
  BlockHopper() : BlockContainer() {}
  BlockHopper(jobject instance) : BlockContainer(instance) {}
};