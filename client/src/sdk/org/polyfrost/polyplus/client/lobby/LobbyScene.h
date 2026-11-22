#pragma once

#include <vector>

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/java/util/List.h"
#include "sdk/org/polyfrost/polyplus/client/lobby/LobbyAvatar.h"

// org.polyfrost.polyplus.client.lobby.LobbyScene, the singleton that owns PolyPlus's 3D lobby world.
// The player models live in the private static LobbyScene.live (a LobbyScene$Live), JNI ignores the
// access modifier so we read it directly. These are PolyPlus internals, they can change in any update:
// every lookup fails soft (empty list / null avatar) when a name is missing.
class LobbyScene
{
public:
  // True while a lobby scene is built (the PolyPlus lobby screen is / was just open).
  static bool IsActive()
  {
    jobject live = GetLive();
    if (!live)
      return false;
    Sponge::Java::Env()->DeleteLocalRef(live);
    return true;
  }

  // Every player model in the lobby: your own avatar plus friends / party members.
  static std::vector<LobbyAvatar> GetAvatars()
  {
    std::vector<LobbyAvatar> avatars;

    jobject live = GetLive();
    if (!live)
      return avatars;

    jobject listObj = Sponge::Java::mapper->CallMethod<jobject>(s_getAvatars, live);
    Sponge::Java::Env()->DeleteLocalRef(live);
    if (!listObj)
      return avatars;

    avatars = List(listObj).ToVector<LobbyAvatar>();
    Sponge::Java::Env()->DeleteLocalRef(listObj);
    return avatars;
  }

  // Your own avatar, empty (GetInstance() == nullptr) when there is none.
  static LobbyAvatar GetLocalAvatar()
  {
    LobbyAvatar local;
    for (LobbyAvatar &avatar : GetAvatars())
    {
      if (!local.GetInstance() && avatar.IsLocal())
        local = avatar;
      else
        Sponge::Java::Env()->DeleteLocalRef(avatar.GetInstance());
    }
    return local;
  }

  // Everyone except your own avatar.
  static std::vector<LobbyAvatar> GetFriendAvatars()
  {
    std::vector<LobbyAvatar> friends;
    for (LobbyAvatar &avatar : GetAvatars())
    {
      if (avatar.IsLocal())
        Sponge::Java::Env()->DeleteLocalRef(avatar.GetInstance());
      else
        friends.push_back(avatar);
    }
    return friends;
  }

  // The avatar the user clicked, empty when nothing is selected.
  static LobbyAvatar GetSelectedAvatar()
  {
    if (!Init())
      return LobbyAvatar();
    return LobbyAvatar(Sponge::Java::mapper->GetField<jobject>(s_selected));
  }

private:
  static jobject GetLive()
  {
    if (!Init())
      return nullptr;
    return Sponge::Java::mapper->GetField<jobject>(s_live);
  }

  static bool Init()
  {
    bool sceneJustResolved, liveJustResolved;
    if (!s_sceneClass.Resolve(sceneJustResolved) || !s_liveClass.Resolve(liveJustResolved))
      return false;

    JNIEnv *env = Sponge::Java::Env();
    if (sceneJustResolved)
    {
      s_live = CFieldID(env->GetStaticFieldID(s_sceneClass.clazz, "live", "Lorg/polyfrost/polyplus/client/lobby/LobbyScene$Live;"), true, s_sceneClass.clazz);
      CheckAndLogException(env);
      s_selected = CFieldID(env->GetStaticFieldID(s_sceneClass.clazz, "selected", "Lorg/polyfrost/polyplus/client/lobby/LobbyAvatar;"), true, s_sceneClass.clazz);
      CheckAndLogException(env);
    }
    if (liveJustResolved)
    {
      s_getAvatars = CMethodID(env->GetMethodID(s_liveClass.clazz, "getAvatars", "()Ljava/util/List;"), false, s_liveClass.clazz);
      CheckAndLogException(env);
    }
    return true;
  }

  inline static PolyPlus::LazyClass s_sceneClass{"org/polyfrost/polyplus/client/lobby/LobbyScene"};
  inline static PolyPlus::LazyClass s_liveClass{"org/polyfrost/polyplus/client/lobby/LobbyScene$Live"};
  inline static CFieldID s_live;
  inline static CFieldID s_selected;
  inline static CMethodID s_getAvatars;
};
