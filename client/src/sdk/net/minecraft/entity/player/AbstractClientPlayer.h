#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/entity/player/EntityPlayer.h"

class AbstractClientPlayer : public EntityPlayer
{
public:
  AbstractClientPlayer() : EntityPlayer() {}
  AbstractClientPlayer(jobject instance) : EntityPlayer(instance) {}
};