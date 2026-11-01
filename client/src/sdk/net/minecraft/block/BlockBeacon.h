#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockContainer.h"

class BlockBeacon : public BlockContainer
{
public:
  BlockBeacon() : BlockContainer() {}
  BlockBeacon(jobject instance) : BlockContainer(instance) {}
};