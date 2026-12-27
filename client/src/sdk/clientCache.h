#pragma once

#include <vector>
#include <atomic>
#include <chrono>
#include <mutex>
#include <optional>
#include <string>
#include <atomic>

#include "sdk/sdk.h"
#include "sdk/org/polyfrost/polyplus/client/lobby/LobbyScene.h"
#include "util/geometry.h"
#include "util/camera.h"
#include "util/math.h"

struct EntityCache
{
  Vector3 pos{0,0,0};
  Vector3 lastTickPos{0,0,0};
  float eyeHeight = 0.f;
  float height = 0.f;
  float width = 0.f;
  std::string name = "";
  float health = 0.f;
  float maxHealth = 0.f;
  Vector2 angles{0,0};
  int hurtTime = 0;

  // model pose, used by the skeleton esp
  Vector2 prevAngles{0,0};
  float bodyYaw = 0.f;
  float prevBodyYaw = 0.f;
  float headYaw = 0.f;
  float prevHeadYaw = 0.f;
  float limbSwing = 0.f;
  float limbSwingAmount = 0.f;
  float prevLimbSwingAmount = 0.f;
  bool isSneaking = false;
  float swingProgress = 0.f;
  float prevSwingProgress = 0.f;
  float modelScale = 1.f; // render scale of the model, PolyPlus lobby avatars shrink / grow (fade in and out, dragging)

  bool pp_isLocal = false;

  EntityCache(Vector3 pos, Vector3 lastTickPos, float eyeHeight, float height, float width, std::string name, float health, float maxHealth, Vector2 angels, int hurtTime, Vector2 prevAngles, float bodyYaw, float prevBodyYaw, float headYaw, float prevHeadYaw, float limbSwing, float limbSwingAmount, float prevLimbSwingAmount, bool isSneaking)
      : pos(pos), lastTickPos(lastTickPos), eyeHeight(eyeHeight), height(height), width(width), name(name), health(health), maxHealth(maxHealth), angles(angels), hurtTime(hurtTime), prevAngles(prevAngles), bodyYaw(bodyYaw), prevBodyYaw(prevBodyYaw), headYaw(headYaw), prevHeadYaw(prevHeadYaw), limbSwing(limbSwing), limbSwingAmount(limbSwingAmount), prevLimbSwingAmount(prevLimbSwingAmount), isSneaking(isSneaking)
  {
  }

  EntityCache(EntityPlayer plyr)
  {
    this->pos = plyr.GetPosition();
    this->lastTickPos = plyr.GetLastTickPosition();
    this->eyeHeight = plyr.GetEyeHeight();
    this->height = plyr.GetHeight();
    this->width = plyr.GetWidth();
    this->name = plyr.GetName();
    this->health = plyr.GetHealth();
    this->maxHealth = plyr.GetMaxHealth();
    this->angles = plyr.GetAngles();
    this->hurtTime = plyr.GetHurtTime();
    this->prevAngles = Vector2(plyr.GetPrevYaw(), plyr.GetPrevPitch());
    this->bodyYaw = plyr.GetRenderYawOffset();
    this->prevBodyYaw = plyr.GetPrevRenderYawOffset();
    this->headYaw = plyr.GetRotationYawHead();
    this->prevHeadYaw = plyr.GetPrevRotationYawHead();
    this->limbSwing = plyr.GetLimbSwing();
    this->limbSwingAmount = plyr.GetLimbSwingAmount();
    this->prevLimbSwingAmount = plyr.GetPrevLimbSwingAmount();
    this->isSneaking = plyr.IsSneaking();
    this->swingProgress = plyr.GetSwingProgress();
    this->prevSwingProgress = plyr.GetPrevSwingProgress();
  }

  EntityCache() {}

  // Interpolated position relative to the render position, ready for WorldToScreen.
  Vector3 GetRenderPos(Vector3 renderPos, float renderPartialTicks) const
  {
    return this->lastTickPos + (this->pos - this->lastTickPos) * renderPartialTicks - renderPos;
  }
};

namespace Sponge::ClientCache
{
  inline std::atomic<bool> isValid(false);
  inline std::atomic<bool> isInGame(false);
  inline std::atomic<bool> isInLobby(false);

  inline float fps = 0.f;
  inline float ping = 0.f;
  inline float tps = 0.f;

  namespace Internal
  {
    // Written by the module thread, read by the render thread (InfoDock). Always go through GetUsername().
    inline std::mutex usernameMutex;
    inline std::string username;
  }

  inline std::string GetUsername()
  {
    std::lock_guard lock(Internal::usernameMutex);
    return Internal::username;
  }

  inline bool isInGui = false;
  inline bool isInInventory = false;
  inline bool isLookingAtBlock = false;
  inline bool isLookingAtEntity = false;
  inline Entity lookedAtEntity;

  inline float renderPartialTicks = 1.f;

  inline Matrix4 modelView;
  inline Matrix4 projection;
  inline Vector3 renderPosition;
  inline Vector3 viewerPosition;
  inline int thirdPersonView;

  inline EntityCache player;
  inline std::vector<EntityCache> players;
  inline std::vector<jobject> playerRefs; // global refs matching "players", handed over to FrameData
  inline bool playerListChanged = false;  // "players" was rebuilt (once per tick), FrameData takes the new refs

  inline std::atomic<bool> matricesFromRenderThread = false; // set by FrameData while it reads valid matrices every frame

  inline ItemStack handItem; // local ref, only valid during the update that set it

  namespace Internal
  {
    // Read the first time a module asks for them in an update, cleared by the next one
    inline std::optional<std::string> handItemName;
    inline std::optional<std::vector<ItemStack>> inventoryItems;
    inline std::optional<std::vector<ItemStack>> armorItems;
  }

  // Unlocalized name of the held item, empty without one. Module thread only, like the item lists below.
  inline const std::string &GetHandItemName()
  {
    if (!Internal::handItemName)
      Internal::handItemName = handItem.GetItem().GetUnlocalizedName();
    return *Internal::handItemName;
  }

  // local refs, only valid during the current update
  inline const std::vector<ItemStack> &GetInventoryItems()
  {
    if (!Internal::inventoryItems)
      Internal::inventoryItems = SDK::minecraft->GetThePlayer().GetInventoryPlayer().GetMainInventory();
    return *Internal::inventoryItems;
  }

  // local refs, only valid during the current update
  inline const std::vector<ItemStack> &GetArmorItems()
  {
    if (!Internal::armorItems)
      Internal::armorItems = SDK::minecraft->GetThePlayer().GetInventoryPlayer().GetArmorInventory();
    return *Internal::armorItems;
  }

  // ActiveRenderInfo's buffers can briefly hold other matrices, only a perspective projection is the world camera.
  inline bool IsWorldProjection(const Matrix4 &projection)
  {
    return fabsf(projection.m[2][3] + 1.f) < 0.001f && fabsf(projection.m[3][3]) < 0.001f;
  }

  inline float mouseSensitivity;
  inline float fov;

  inline bool Validate()
  {
    isValid = SDK::minecraft->GetInstance() != nullptr;
    isInGame = isValid == false ? false : isInGame.load(); // prob wont call "IsInGame()" if game isnt valid, so prevent "isInGame" from being true.
    isInLobby = isValid == false ? false : isInLobby.load();
    return isValid;
  }

  // Also updates isInLobby.
  inline bool IsInGame()
  {
    isInLobby = isValid && SDK::minecraft->IsInPolyPlusLobbyScreen();
    isInGame = isValid && !isInLobby && SDK::minecraft->GetThePlayer().GetInstance() != nullptr;
    return isInGame;
  }

  namespace Internal
  {
    // Most of the cache only changes once per game tick (50ms), only movement is read every update.
    constexpr std::chrono::milliseconds TickInterval{50};
    inline std::chrono::steady_clock::time_point lastTickUpdate;

    // Our own global refs to the players in "players" (same order), so their movement can be read every update
    // without rebuilding the list. FrameData gets separate refs through playerRefs.
    inline std::vector<jobject> trackedRefs;

    struct MotionFields
    {
      jfieldID posX, posY, posZ;
      jfieldID lastTickPosX, lastTickPosY, lastTickPosZ;
      jfieldID yaw, pitch, prevYaw, prevPitch;
      jfieldID bodyYaw, prevBodyYaw, headYaw, prevHeadYaw;
      jfieldID limbSwing, limbSwingAmount, prevLimbSwingAmount;
      jfieldID swingProgress, prevSwingProgress;
    };
    inline MotionFields motionFields{};
    inline bool motionResolved = false;
    inline bool motionOk = false;

    // Positions are required, without them movement is only read once per tick. Pose fields are optional.
    inline bool ResolveMotionFields()
    {
      if (motionResolved)
        return motionOk;
      motionResolved = true;

      auto id = [](const char *clazz, const char *field)
      { return Java::mapper->GetFieldID(clazz, field).fieldId; };

      motionFields = MotionFields{
          id("Entity", "posX"), id("Entity", "posY"), id("Entity", "posZ"),
          id("Entity", "lastTickPosX"), id("Entity", "lastTickPosY"), id("Entity", "lastTickPosZ"),
          id("Entity", "rotationYaw"), id("Entity", "rotationPitch"), id("Entity", "prevRotationYaw"), id("Entity", "prevRotationPitch"),
          id("EntityLivingBase", "renderYawOffset"), id("EntityLivingBase", "prevRenderYawOffset"),
          id("EntityLivingBase", "rotationYawHead"), id("EntityLivingBase", "prevRotationYawHead"),
          id("EntityLivingBase", "limbSwing"), id("EntityLivingBase", "limbSwingAmount"), id("EntityLivingBase", "prevLimbSwingAmount"),
          id("EntityLivingBase", "swingProgress"), id("EntityLivingBase", "prevSwingProgress"),
      };

      const MotionFields &f = motionFields;
      motionOk = f.posX && f.posY && f.posZ && f.lastTickPosX && f.lastTickPosY && f.lastTickPosZ;
      if (!motionOk)
        LOG_ERROR("ClientCache: position fields could not be resolved, players only update once per tick");

      return motionOk;
    }

    // Raw field reads with cached ids, the cheap part of EntityCache(EntityPlayer) that changes every tick.
    inline void ReadMotion(jobject entity, EntityCache &e)
    {
      JNIEnv *env = Java::env;
      const MotionFields &f = motionFields;

      auto readFloat = [&](jfieldID fieldId, float &value)
      {
        if (fieldId)
          value = env->GetFloatField(entity, fieldId);
      };

      e.pos = Vector3((float)env->GetDoubleField(entity, f.posX), (float)env->GetDoubleField(entity, f.posY), (float)env->GetDoubleField(entity, f.posZ));
      e.lastTickPos = Vector3((float)env->GetDoubleField(entity, f.lastTickPosX), (float)env->GetDoubleField(entity, f.lastTickPosY), (float)env->GetDoubleField(entity, f.lastTickPosZ));

      readFloat(f.yaw, e.angles.x);
      readFloat(f.pitch, e.angles.y);
      readFloat(f.prevYaw, e.prevAngles.x);
      readFloat(f.prevPitch, e.prevAngles.y);
      readFloat(f.bodyYaw, e.bodyYaw);
      readFloat(f.prevBodyYaw, e.prevBodyYaw);
      readFloat(f.headYaw, e.headYaw);
      readFloat(f.prevHeadYaw, e.prevHeadYaw);
      readFloat(f.limbSwing, e.limbSwing);
      readFloat(f.limbSwingAmount, e.limbSwingAmount);
      readFloat(f.prevLimbSwingAmount, e.prevLimbSwingAmount);
      readFloat(f.swingProgress, e.swingProgress);
      readFloat(f.prevSwingProgress, e.prevSwingProgress);
    }

    inline void ReleaseTracked()
    {
      for (jobject ref : trackedRefs)
        Java::env->DeleteGlobalRef(ref);
      trackedRefs.clear();
    }

    inline void ClearPlayers()
    {
      ReleaseTracked();
      players.clear();
      lastTickUpdate = {}; // the first update back in game rebuilds everything
    }

    enum class Source
    {
      None,
      World,
      Lobby,
    };
    inline Source lastSource = Source::None;

    inline int lobbyLocalIndex = -1;
  }

  inline void UpdateCamera()
  {
    renderPartialTicks = SDK::minecraft->GetTimer().GetRenderPartialTicks();

    if (!matricesFromRenderThread)
    {
      Matrix4 newModelView = SDK::activeRenderInfo->GetModelView();
      Matrix4 newProjection = SDK::activeRenderInfo->GetProjection();
      if (IsWorldProjection(newProjection))
      {
        modelView = newModelView;
        projection = newProjection;
      }
    }

    RenderManager renderManager = SDK::minecraft->GetRenderManager();
    renderPosition = renderManager.GetRenderPos();
    viewerPosition = renderManager.GetViewerPos();
  }

  // Lobby, once per tick: rebuilds "players" from PolyPlus's lobby avatars.
  inline void UpdateLobbyTick()
  {
    Internal::ReleaseTracked();
    Internal::lobbyLocalIndex = -1;
    player = EntityCache();

    std::vector<EntityCache> tempPlayers;
    for (LobbyAvatar avatar : LobbyScene::GetAvatars())
    {
      // leaving / faded out, PolyPlus removes it from the list shortly
      if (avatar.IsDismissed())
        continue;

      EntityCache entity(avatar);
      std::string displayName = avatar.GetDisplayName();
      if (!displayName.empty())
        entity.name = displayName;
      entity.pp_isLocal = avatar.IsLocal();
      entity.modelScale = avatar.GetScale();

      if (entity.pp_isLocal && Internal::lobbyLocalIndex < 0)
      {
        Internal::lobbyLocalIndex = (int)tempPlayers.size();
        player = entity;
      }

      tempPlayers.push_back(entity);
      Internal::trackedRefs.push_back(Java::env->NewGlobalRef(avatar.GetInstance()));
      playerRefs.push_back(Java::env->NewGlobalRef(avatar.GetInstance()));
    }
    players = std::move(tempPlayers);
    playerListChanged = true;
  }

  // Lobby, between ticks: only movement.
  inline void UpdateLobbyMotion()
  {
    if (!Internal::ResolveMotionFields())
      return;

    for (size_t i = 0; i < players.size() && i < Internal::trackedRefs.size(); i++)
      Internal::ReadMotion(Internal::trackedRefs[i], players[i]);

    if (Internal::lobbyLocalIndex >= 0 && Internal::lobbyLocalIndex < (int)players.size())
      player = players[Internal::lobbyLocalIndex];
  }

  // Once per tick: the player list and everything that doesn't change between ticks.
  inline void UpdateTick(EntityPlayerSP &thePlayer)
  {
    player = EntityCache(thePlayer);

    GameSettings gameSettings = SDK::minecraft->GetGameSettings();
    thirdPersonView = gameSettings.GetThirdPersonView();
    mouseSensitivity = gameSettings.GetSensitivity();
    fov = gameSettings.GetFOV();

    ping = thePlayer.GetNetworkPlayerInfo().GetResponseTime();

    // Player List
    WorldClient theWorld = SDK::minecraft->GetTheWorld();

    Internal::ReleaseTracked();
    std::vector<EntityCache> tempPlayers;
    for (EntityPlayer plyr : theWorld.GetPlayerEntities())
    {
      // Check for local player
      if (Sponge::Java::env->IsSameObject(plyr.GetInstance(), thePlayer.GetInstance()))
        continue;

      tempPlayers.push_back(EntityCache(plyr));
      Internal::trackedRefs.push_back(Java::env->NewGlobalRef(plyr.GetInstance()));
      playerRefs.push_back(Java::env->NewGlobalRef(plyr.GetInstance()));
    }
    players = std::move(tempPlayers);
    playerListChanged = true;

    // TPS
    static long lastTick = theWorld.GetTotalWorldTime();
    static auto lastTime = std::chrono::steady_clock::now();

    long newTick = theWorld.GetTotalWorldTime();
    auto newTime = std::chrono::steady_clock::now();

    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(newTime - lastTime).count();
    if (elapsed >= 1000)
    {
      long tickDelta = newTick - lastTick;
      double seconds = elapsed / 1000.0;
      double newTPS = tickDelta / seconds;

      tps = newTPS > 20.f ? 20.f : newTPS;

      lastTick = newTick;
      lastTime = newTime;
    }
  }

  // Between ticks: only movement, read straight from the fields.
  inline void UpdateMotion(EntityPlayerSP &thePlayer)
  {
    if (!Internal::ResolveMotionFields())
      return;

    Internal::ReadMotion(thePlayer.GetInstance(), player);

    for (size_t i = 0; i < players.size() && i < Internal::trackedRefs.size(); i++)
      Internal::ReadMotion(Internal::trackedRefs[i], players[i]);
  }

  inline void Update()
  {
    // the previous update's local frame is gone, don't keep its item stacks around
    handItem = ItemStack();
    Internal::handItemName.reset();
    Internal::inventoryItems.reset();
    Internal::armorItems.reset();

    if (!Validate())
      return;

    auto now = std::chrono::steady_clock::now();
    bool tick = now - Internal::lastTickUpdate >= Internal::TickInterval;
    if (tick)
    {
      Internal::lastTickUpdate = now;

      // Put here things that can be done in the main menu. example: FPS
      fps = SDK::minecraft->GetFPS();
      std::string name = SDK::minecraft->GetSession().GetUsername();
      std::lock_guard lock(Internal::usernameMutex);
      Internal::username = std::move(name);
    }

    IsInGame();
    Internal::Source source = isInGame ? Internal::Source::World : isInLobby ? Internal::Source::Lobby : Internal::Source::None;
    if (source != Internal::lastSource)
    {
      Internal::ClearPlayers();
      Internal::lastSource = source;
      Internal::lastTickUpdate = now;
      tick = true;
    }

    if (source == Internal::Source::None)
    {
      Internal::ClearPlayers();
      return;
    }

    if (source == Internal::Source::Lobby)
    {
      isInGui = true;
      isInInventory = false;
      isLookingAtBlock = false;
      lookedAtEntity = Entity();
      isLookingAtEntity = false;

      UpdateCamera();

      if (tick)
        UpdateLobbyTick();
      else
        UpdateLobbyMotion();
      return;
    }

    EntityPlayerSP thePlayer = SDK::minecraft->GetThePlayer();

    isInGui = SDK::minecraft->IsInGui();
    isInInventory = SDK::minecraft->IsInInventory();

    MovingObjectPosition movingObjectPos = SDK::minecraft->GetMovingObjectPosition();
    isLookingAtBlock = movingObjectPos.IsTypeOfBlock();
    lookedAtEntity = movingObjectPos.GetEntityHit();
    isLookingAtEntity = lookedAtEntity.GetInstance() != nullptr;

    UpdateCamera();

    handItem = thePlayer.GetInventoryPlayer().GetCurrentItem();

    if (tick)
      UpdateTick(thePlayer);
    else
      UpdateMotion(thePlayer);
  }

  // Client thread, before the Java interface shuts down.
  inline void Shutdown()
  {
    Internal::ClearPlayers();
  }
}
