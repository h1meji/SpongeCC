#pragma once

#include <string>

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/java/lang/String.h"
#include "sdk/net/minecraft/client/entity/AbstractClientPlayer.h"
#include "sdk/org/polyfrost/polyplus/PolyPlus.h"

// org.polyfrost.polyplus.client.lobby.LobbyAvatar, the player model PolyPlus spawns in its lobby world.
// Extends the client player entity class, so every EntityPlayer / AbstractClientPlayer method works on it.
class LobbyAvatar : public AbstractClientPlayer
{
public:
  LobbyAvatar() : AbstractClientPlayer() {}
  LobbyAvatar(jobject instance) : AbstractClientPlayer(instance) {}

  // True for your own avatar, false for friends / party members.
  bool IsLocal()
  {
    if (!this->GetInstance() || !Init())
      return false;
    return Sponge::Java::mapper->CallMethod<bool>(s_lobbyLocal, this->GetInstance());
  }

  // The name PolyPlus shows above the avatar.
  std::string GetDisplayName()
  {
    if (!this->GetInstance() || !Init())
      return "";
    jobject name = Sponge::Java::mapper->CallMethod<jobject>(s_lobbyDisplayName, this->GetInstance());
    std::string result = String(name).ToString();
    if (name)
      Sponge::Java::Env()->DeleteLocalRef(name);
    return result;
  }

  // Avatar is leaving / faded out (still in the list until PolyPlus removes it).
  bool IsDismissed()
  {
    if (!this->GetInstance() || !Init())
      return false;
    return Sponge::Java::mapper->CallMethod<bool>(s_getDismissed, this->GetInstance());
  }

  // Render scale PolyPlus applies to the model (fade in / out, while dragged), 1 when it can't be read.
  float GetScale()
  {
    if (!this->GetInstance() || !Init())
      return 1.f;
    return Sponge::Java::mapper->CallMethod<float>(s_getScale, this->GetInstance());
  }

  static jclass GetClass()
  {
    return Init() ? s_class.clazz : nullptr;
  }

  static bool IsLobbyAvatar(jobject obj)
  {
    jclass clazz = GetClass();
    return obj && clazz && Sponge::Java::Env()->IsInstanceOf(obj, clazz);
  }

private:
  static bool Init()
  {
    bool justResolved;
    if (!s_class.Resolve(justResolved))
      return false;

    if (justResolved)
    {
      JNIEnv *env = Sponge::Java::Env();
      s_lobbyLocal = CMethodID(env->GetMethodID(s_class.clazz, "lobbyLocal", "()Z"), false, s_class.clazz);
      s_lobbyDisplayName = CMethodID(env->GetMethodID(s_class.clazz, "lobbyDisplayName", "()Ljava/lang/String;"), false, s_class.clazz);
      s_getDismissed = CMethodID(env->GetMethodID(s_class.clazz, "getDismissed", "()Z"), false, s_class.clazz);
      CheckAndLogException(env);
      s_getScale = CMethodID(env->GetMethodID(s_class.clazz, "getScale", "()F"), false, s_class.clazz);
      CheckAndLogException(env);
    }
    return true;
  }

  inline static PolyPlus::LazyClass s_class{"org/polyfrost/polyplus/client/lobby/LobbyAvatar"};
  inline static CMethodID s_lobbyLocal;
  inline static CMethodID s_lobbyDisplayName;
  inline static CMethodID s_getDismissed;
  inline static CMethodID s_getScale;
};
