#pragma once

namespace Sponge
{
  namespace Settings
  {
    //
    // Style Settings
    //
    namespace Style
    {
      inline bool Lowercase = true;
      inline int WindowRounding = 5;
      inline int HudRounding = 3;
      inline float AccentColor[4] = {0.471f, 0.282f, 0.667f, 1.f};
      inline float AccentColor2[4] = {0.627f, 0.478f, 0.78f, 1.f};
      inline float BackgroundColor[4] = {0.f, 0.f, 0.f, 0.8f};
      inline float HudBackgroundColor[4] = {0.f, 0.f, 0.f, 0.8f};
      inline float TextColor[4] = {1.f, 1.f, 1.f, 1.f};
      inline float RedColor[4] = {0.976f, 0.388f, 0.388f, 1.f};
      inline float GreenColor[4] = {0.459f, 0.976f, 0.388f, 1.f};
    }

    //
    // Weapons
    //
    namespace Weapons
    {
      inline constexpr int MaxItems = 64;
      inline constexpr int MaxNameLength = 64;

      // unlocalized item names, the list ends at the first empty entry
      inline char Items[MaxItems][MaxNameLength]{
          "item.swordWood",
          "item.swordStone",
          "item.swordIron",
          "item.swordGold",
          "item.swordDiamond"};
    }

    //
    // Left Clicker
    //
    namespace LeftClicker
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
      inline int MinCps = 15;
      inline int MaxCps = 20;
      inline bool BlockCheck = true;
      inline bool AutoBlock = false;
      inline bool WeaponOnly = false;
      inline bool AllowInInventory = false;
      inline float InventoryMultiplier = 1.f;

      inline bool AdvancedMode = false;
      inline float DropChance = 5.f;
      inline float SpikeChance = 8.f;
      inline float SpikeMultiplier = 1.3f;
      inline float Kurtosis = 1.f;
      inline bool BurstEnabled = true;
      inline float BurstChance = 15.f;
    }

    //
    // No Right Click Delay
    //
    namespace NoRightClickDelay
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
    }

    //
    // Player ESP
    //
    namespace PlayerESP
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
      inline bool ShowHealth = true;
      inline int BoxType = 0;
      inline const char *BoxTypeList[3]{"Dynamic 2D Box", "3D Box", "Skeleton"};
      inline float LineColor[4] = {1.f, 1.f, 1.f, 1.f};
      inline float LineThickness = 2.f;
      inline bool HighlightHitPlayers = true;
      inline float LineColorHit[4] = {1.f, 0.f, 0.f, 1.f};

      // 2D Box Settings
      inline bool FilledBox = true;
      inline float FilledBoxTopColor[4] = {1.f, 1.f, 1.f, 0.f};
      inline float FilledBoxBottomColor[4]{1.f, 1.f, 1.f, .5f};
    }

    //
    // Debug HUD
    //
    namespace DebugHUD
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
      inline int MaxGraphSize = 25;
    }

    //
    // Info Dock
    //
    namespace InfoDock
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
      inline bool ShowFPS = true;
      inline bool ShowPing = true;
      inline bool ShowTPS = true;
      inline bool ShowSpeed = true;
      inline bool ShowCoords = true;
      inline bool ShowUsername = true;
      inline bool ShowIRLTime = true;
    }

    //
    // Right Clicker
    //
    namespace RightClicker
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
      inline int MinCps = 15;
      inline int MaxCps = 20;
      inline bool BlockOnly = false;
      inline bool AllowInInventory = false;
      inline float InventoryMultiplier = 1.f;

      inline bool AdvancedMode = false;
      inline float DropChance = 5.f;
      inline float SpikeChance = 8.f;
      inline float SpikeMultiplier = 1.3f;
      inline float Kurtosis = 1.f;
      inline bool BurstEnabled = true;
      inline float BurstChance = 15.f;
    }

    //
    // Aim Assist
    //
    namespace AimAssist
    {
      inline bool Enabled = false;
      inline int Key = 0x0;

      inline float Smoothness = 15.f;
      inline float FOV = 35.f;
      inline float LockDistance = 4.f;
      inline float RandomYaw = 2;
      inline float RandomPitch = .075f;
      inline bool StrafeAdaptive = true;
      inline float StrafeAdaptiveOffset = 3.f;
      inline float Multipoint = 80.f;

      inline int TargetPriority = 0;
      inline const char *TargetPriorityList[3]{"Closest to Crosshair", "Distance", "Health"};

      // Checks
      inline bool WeaponOnly = true;
      inline bool RequireVisibility = true;     // Target must be visible (not behind blocks)
      inline bool RequireSprint = false;        // Player must be sprinting
      inline bool BlockCheck = false;           // Disable when looking at a block
      inline bool IgnoreInvisible = true;       // Ignore invisible targets
      inline bool RequireMousePress = true;     // Activate only when mouse is pressed
      inline bool RequireMouseMovement = false; // Only adjust aim when mouse is moving
      inline bool IgnoreFriends = true;

      inline bool Feedback = true;
      inline float FeedbackColor[4] = {1.f, 1.f, 1.f, 1.f};
      inline bool FOVCircle = false;
      inline float FOVCircleColor[4] = {1.f, 1.f, 1.f, 1.f};
    }

    //
    // Reach
    //
    namespace Reach
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
      inline float MinReach = 3.f;
      inline float MaxReach = 3.3f;
      inline float Chance = 100.f;

      // Checks
      inline bool WeaponOnly = false;
      inline bool HitThroughBlocks = false; // Allow reaching through blocks that are closer than the target
      inline bool RequireMousePress = false;
    }

    //
    // Client Brand Changer
    //
    namespace ClientBrandChanger
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
      inline int PresetListIndex = 0;
      inline const char *PresetList[5]{"vanilla", "forge", "lunar", "custom"};
      inline char BrandName[32] = "vanilla";
    }

    //
    // Sprint
    //
    namespace Sprint
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
    }

    //
    // Nametags
    //
    namespace Nametags
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
      inline float Offset = 4.f;
      inline bool ShowHealth = true;
      inline bool ShowDistance = true;
      inline float BackgroundColor[4] = {.06f, .06f, .07f, .75f};
      inline float TextColor[4] = {1.f, 1.f, 1.f, 1.f};

      inline float LineColor[4] = {1.f, 1.f, 1.f, 1.f};
      inline float LineColorFriends[4] = {.0f, 1.f, .0f, 1.f};
      inline bool HighlightHitPlayers = true;
      inline float LineColorHit[4] = {1.f, 0.f, 0.f, 1.f};
    }

    //
    // Auto Weapon
    //
    namespace AutoWeapon
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
    }

    //
    // Spinner
    //
    namespace Spinner
    {
      inline bool Enabled = false;
      inline int Key = 0x0;
      inline float Speed = 720.f; // degrees per second
      inline bool Reverse = false;
      inline bool SpinHead = true;
      inline bool ServerSide = false; // also send the spin to the server so other players see it
    }

    //
    // Watermark
    //
    namespace Watermark
    {
      inline bool Enabled = true;
      inline int Key = 0x0;
      inline bool ShowVersion = true;
    }
  }
}