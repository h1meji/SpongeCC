#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockRedstoneDiode.h"

class BlockRedstoneRepeater : public BlockRedstoneDiode
{
public:
  BlockRedstoneRepeater() : BlockRedstoneDiode() {}
  BlockRedstoneRepeater(jobject instance) : BlockRedstoneDiode(instance) {}
};