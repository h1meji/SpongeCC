#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/client/entity/AbstractClientPlayer.h"

class EntityPlayerSP : public AbstractClientPlayer
{
public:
  EntityPlayerSP() : AbstractClientPlayer() {}
  EntityPlayerSP(jobject instance) : AbstractClientPlayer(instance) {}
};