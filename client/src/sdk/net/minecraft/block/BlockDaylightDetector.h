#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockContainer.h"

class BlockDaylightDetector : public BlockContainer
{
public:
  BlockDaylightDetector() : BlockContainer() {}
  BlockDaylightDetector(jobject instance) : BlockContainer(instance) {}
};