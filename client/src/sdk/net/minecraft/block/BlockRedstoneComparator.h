#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockRedstoneDiode.h"

class BlockRedstoneComparator : public BlockRedstoneDiode
{
public:
  BlockRedstoneComparator() : BlockRedstoneDiode() {}
  BlockRedstoneComparator(jobject instance) : BlockRedstoneDiode(instance) {}
};