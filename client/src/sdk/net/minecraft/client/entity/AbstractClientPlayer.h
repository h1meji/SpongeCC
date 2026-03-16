#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/entity/player/EntityPlayer.h"
#include "sdk/net/minecraft/client/network/NetworkPlayerInfo.h"

class AbstractClientPlayer : public EntityPlayer
{
public:
  AbstractClientPlayer() : EntityPlayer() {}
  AbstractClientPlayer(jobject instance) : EntityPlayer(instance) {}

  NetworkPlayerInfo GetNetworkPlayerInfo()
  {
    if (this->GetInstance() == nullptr)
      return nullptr;

    CMethodID getPlayerInfoM = Sponge::Java::mapper->GetMethodID("AbstractClientPlayer", "getPlayerInfo");
    jobject networkPlayerInfoObj = Sponge::Java::mapper->CallMethod<jobject>(getPlayerInfoM, this->GetInstance());
    return NetworkPlayerInfo(networkPlayerInfoObj);
  }
};