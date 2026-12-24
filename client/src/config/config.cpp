#include "config.h"
#include "pch.h"

#include <shlobj.h>
#include <fstream>

#include "util/logger.h"
#include "modules/modules.h"
#include "settings.h"
#include "util/keys.h"

#include <imgui/imgui.h>

std::string EnsureDirectory(const std::filesystem::path &dir)
{
  std::error_code ec;
  if (!std::filesystem::exists(dir, ec))
  {
    std::filesystem::create_directories(dir, ec);
    if (ec)
    {
      LOG_ERROR("Failed to create folder '%s': %s", dir.string().c_str(), ec.message().c_str());
      return "";
    }
  }

  return dir.string();
}

std::string Sponge::Config::GetDocumentsPath()
{
  char path[MAX_PATH];

  if (SHGetFolderPathA(NULL, CSIDL_PERSONAL, NULL, 0, path) == S_OK)
    return std::string(path);

  LOG_ERROR("Failed to get Documents folder");

  return "";
}

std::string Sponge::Config::GetClientParentPath()
{
  std::string documentsPath = GetDocumentsPath();
  if (documentsPath == "")
    return "";

  return EnsureDirectory(std::filesystem::path(documentsPath) / std::filesystem::path(PARENT_FOLDER_NAME));
}

std::string Sponge::Config::GetConfigPath()
{
  std::string clientParentPath = GetClientParentPath();
  if (clientParentPath == "")
    return "";

  return EnsureDirectory(std::filesystem::path(clientParentPath) / std::filesystem::path("config"));
}

std::string Sponge::Config::GetLogPath()
{
  std::string clientParentPath = GetClientParentPath();
  if (clientParentPath == "")
    return "";

  return EnsureDirectory(std::filesystem::path(clientParentPath) / std::filesystem::path("logs"));
}

namespace
{
  json defaultSettings;

  std::filesystem::path ConfigFilePath(const std::string &name)
  {
    return std::filesystem::path(Sponge::Config::GetConfigPath()) / (name + Sponge::Config::FILE_SUFFIX);
  }

  // Existing configs only need to stay inside the config folder, the stricter rules are for new names.
  bool IsSafeName(const std::string &name)
  {
    return !name.empty() && name != "." && name != ".." && name.find_first_of("/\\:") == std::string::npos;
  }
}

std::vector<Sponge::Config::ConfigInfo> Sponge::Config::GetConfigs()
{
  std::vector<ConfigInfo> configs;
  std::string path = GetConfigPath();

  if (path == "")
    return configs;

  std::error_code ec;
  std::filesystem::directory_iterator it(path, ec), end;
  for (; !ec && it != end; it.increment(ec))
  {
    const std::filesystem::directory_entry &entry = *it;
    std::error_code entryEc;
    if (!entry.is_regular_file(entryEc) || entry.path().extension() != FILE_SUFFIX)
      continue;

    try
    {
      configs.push_back(ConfigInfo{entry.path().stem().string(), entry.last_write_time(entryEc)});
    }
    catch (const std::exception &)
    {
    }
  }

  std::sort(configs.begin(), configs.end(), [](const ConfigInfo &a, const ConfigInfo &b)
            { return a.modified > b.modified; });

  return configs;
}

bool Sponge::Config::IsValidConfigName(const std::string &name, std::string *error)
{
  auto fail = [&](const char *message)
  {
    if (error)
      *error = message;
    return false;
  };

  if (name.empty())
    return fail("Enter a name first.");

  if (name.size() > MAX_NAME_LENGTH)
    return fail("Name is too long.");

  if (name.find_first_of("<>:\"/\\|?*") != std::string::npos)
    return fail("Name can't contain < > : \" / \\ | ? *");

  for (unsigned char c : name)
  {
    if (c < 32)
      return fail("Name contains invalid characters.");
  }

  // names Windows reserves for devices
  std::string upper = name;
  std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c)
                 { return (char)std::toupper(c); });
  static const char *reserved[] = {"CON", "PRN", "AUX", "NUL", "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
                                   "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"};
  for (const char *r : reserved)
  {
    if (upper == r)
      return fail("That name is reserved by Windows.");
  }

  return true;
}

bool Sponge::Config::ConfigExists(const std::string &name)
{
  std::error_code ec;
  return IsSafeName(name) && std::filesystem::exists(ConfigFilePath(name), ec);
}

bool Sponge::Config::LoadConfig(const std::string &name)
{
  if (!IsSafeName(name))
  {
    LOG_ERROR("Failed to load config '%s', invalid name", name.c_str());
    return false;
  }

  std::ifstream file(ConfigFilePath(name));
  if (!file.is_open())
  {
    LOG_ERROR("Failed to load config '%s', cannot open config file", name.c_str());
    return false;
  }

  try
  {
    json j;
    file >> j;
    file.close();

    if (!LoadSettingsFromJson(j))
      return false;
  }
  catch (const std::exception &e)
  {
    LOG_ERROR("Failed to load config '%s': %s", name.c_str(), e.what());
    return false;
  }

  activeConfig = name;
  return true;
}

bool Sponge::Config::SaveConfig(const std::string &name)
{
  if (!IsValidConfigName(name) && !ConfigExists(name))
  {
    LOG_ERROR("Failed to save config '%s', invalid name", name.c_str());
    return false;
  }

  json j;
  if (!SaveSettingsToJson(j))
    return false;

  std::ofstream file(ConfigFilePath(name));
  if (!file.is_open())
  {
    LOG_ERROR("Failed to save config '%s', cannot open config file", name.c_str());
    return false;
  }

  // replace: a name cut off mid UTF-8 character by snprintf would otherwise make dump() throw
  file << j.dump(2, ' ', false, json::error_handler_t::replace);
  file.close();

  activeConfig = name;
  return true;
}

bool Sponge::Config::RenameConfig(const std::string &from, const std::string &to)
{
  if (!ConfigExists(from) || !IsValidConfigName(to) || ConfigExists(to))
  {
    LOG_ERROR("Failed to rename config '%s' to '%s'", from.c_str(), to.c_str());
    return false;
  }

  std::error_code ec;
  std::filesystem::rename(ConfigFilePath(from), ConfigFilePath(to), ec);
  if (ec)
  {
    LOG_ERROR("Failed to rename config '%s' to '%s': %s", from.c_str(), to.c_str(), ec.message().c_str());
    return false;
  }

  if (activeConfig == from)
    activeConfig = to;
  return true;
}

bool Sponge::Config::DeleteConfig(const std::string &name)
{
  if (!ConfigExists(name))
  {
    LOG_ERROR("Failed to delete config '%s', it does not exist", name.c_str());
    return false;
  }

  std::error_code ec;
  if (!std::filesystem::remove(ConfigFilePath(name), ec))
  {
    LOG_ERROR("Failed to delete config '%s': %s", name.c_str(), ec.message().c_str());
    return false;
  }

  if (activeConfig == name)
    activeConfig.clear();
  return true;
}

void Sponge::Config::CaptureDefaults()
{
  defaultSettings = json();
  SaveSettingsToJson(defaultSettings);
}

bool Sponge::Config::ResetToDefaults()
{
  if (defaultSettings.is_null())
    return false;

  activeConfig.clear();
  return LoadSettingsFromJson(defaultSettings);
}

bool Sponge::Config::IsValidObject(const json &j, std::string key)
{
  return j.contains(key) && j[key].is_object();
}

namespace
{
  bool ReadBool(const json &j, const char *key, bool def)
  {
    auto it = j.find(key);
    return it != j.end() && it->is_boolean() ? it->get<bool>() : def;
  }

  int ReadInt(const json &j, const char *key, int def, int min, int max)
  {
    auto it = j.find(key);
    if (it == j.end() || !it->is_number())
      return def;

    double v = it->get<double>(); // also accepts 15.0, and can't overflow before the clamp
    return (int)std::clamp(v, (double)min, (double)max);
  }

  float ReadFloat(const json &j, const char *key, float def, float min, float max)
  {
    auto it = j.find(key);
    if (it == j.end() || !it->is_number())
      return def;

    double v = it->get<double>();
    return (float)std::clamp(v, (double)min, (double)max);
  }

  // 0 means unbound, anything else must be a valid index into Keys::keys
  int ReadKey(const json &j)
  {
    return ReadInt(j, "Key", 0x0, 0, IM_ARRAYSIZE(Sponge::Keys::keys) - 1);
  }

  // min/max pairs from a range slider, min can't end up above max
  template <typename T>
  void FixRange(T &min, T &max)
  {
    if (min > max)
      std::swap(min, max);
  }
}

bool Sponge::Config::LoadSettingsFromJson(const json &j)
{
  // some modules do more than flip a flag when toggled (java hooks, held keys), so remember the
  // enabled states and toggle those that changed through SetEnabled once everything is loaded
  std::vector<bool> wasEnabled;
  for (const std::unique_ptr<ModuleBase> &module : Modules::m_modules)
    wasEnabled.push_back(module->IsEnabled());

  if (IsValidObject(j, "Style"))
  {
    const auto &style = j["Style"];
    Settings::Style::Lowercase = ReadBool(style, "Lowercase", true);
    Settings::Style::WindowRounding = ReadInt(style, "WindowRounding", 5, 0, 100);
    Settings::Style::HudRounding = ReadInt(style, "HudRounding", 3, 0, 36);
    LoadColor(style, "AccentColor", Settings::Style::AccentColor);
    LoadColor(style, "AccentColor2", Settings::Style::AccentColor2);
    LoadColor(style, "BackgroundColor", Settings::Style::BackgroundColor);
    LoadColor(style, "HudBackgroundColor", Settings::Style::HudBackgroundColor);
    LoadColor(style, "TextColor", Settings::Style::TextColor);
    LoadColor(style, "RedColor", Settings::Style::RedColor);
    LoadColor(style, "GreenColor", Settings::Style::GreenColor);
  }

  if (j.contains("Weapons") && j["Weapons"].is_array())
  {
    memset(Settings::Weapons::Items, 0, sizeof(Settings::Weapons::Items));

    int i = 0;
    for (const auto &item : j["Weapons"])
    {
      if (i >= Settings::Weapons::MaxItems)
        break;

      if (!item.is_string() || item.get<std::string>().empty())
        continue;

      snprintf(Settings::Weapons::Items[i++], Settings::Weapons::MaxNameLength, "%s", item.get<std::string>().c_str());
    }
  }

  if (IsValidObject(j, "LeftClicker"))
  {
    const auto &leftClicker = j["LeftClicker"];
    Settings::LeftClicker::Enabled = ReadBool(leftClicker, "Enabled", false);
    Settings::LeftClicker::Key = ReadKey(leftClicker);
    Settings::LeftClicker::MinCps = ReadInt(leftClicker, "MinCps", 15, 1, 30);
    Settings::LeftClicker::MaxCps = ReadInt(leftClicker, "MaxCps", 20, 1, 30);
    FixRange(Settings::LeftClicker::MinCps, Settings::LeftClicker::MaxCps);
    Settings::LeftClicker::BlockCheck = ReadBool(leftClicker, "BlockCheck", true);
    Settings::LeftClicker::AutoBlock = ReadBool(leftClicker, "AutoBlock", false);
    Settings::LeftClicker::WeaponOnly = ReadBool(leftClicker, "WeaponOnly", false);
    Settings::LeftClicker::AllowInInventory = ReadBool(leftClicker, "AllowInventory", false);
    Settings::LeftClicker::InventoryMultiplier = ReadFloat(leftClicker, "InventoryMultiplier", 1.f, 1.f, 10.f);

    Settings::LeftClicker::AdvancedMode = ReadBool(leftClicker, "AdvancedMode", false);
    Settings::LeftClicker::DropChance = ReadFloat(leftClicker, "DropChance", 5.f, 0.f, 20.f);
    Settings::LeftClicker::SpikeChance = ReadFloat(leftClicker, "SpikeChance", 8.f, 0.f, 30.f);
    Settings::LeftClicker::SpikeMultiplier = ReadFloat(leftClicker, "SpikeMultiplier", 1.3f, 0.f, 3.f);
    Settings::LeftClicker::Kurtosis = ReadFloat(leftClicker, "Kurtosis", 1.f, 0.f, 5.f);
    Settings::LeftClicker::BurstEnabled = ReadBool(leftClicker, "BurstEnabled", true);
    Settings::LeftClicker::BurstChance = ReadFloat(leftClicker, "BurstChance", 15.f, 5.f, 40.f);
  }

  if (IsValidObject(j, "NoRightClickDelay"))
  {
    const auto &noRightClickDelay = j["NoRightClickDelay"];
    Settings::NoRightClickDelay::Enabled = ReadBool(noRightClickDelay, "Enabled", false);
    Settings::NoRightClickDelay::Key = ReadKey(noRightClickDelay);
  }

  if (IsValidObject(j, "PlayerESP"))
  {
    const auto &playerESP = j["PlayerESP"];
    Settings::PlayerESP::Enabled = ReadBool(playerESP, "Enabled", false);
    Settings::PlayerESP::Key = ReadKey(playerESP);
    Settings::PlayerESP::ShowHealth = ReadBool(playerESP, "ShowHealth", true);
    Settings::PlayerESP::BoxType = ReadInt(playerESP, "BoxType", 0, 0, IM_ARRAYSIZE(Settings::PlayerESP::BoxTypeList) - 1);
    LoadColor(playerESP, "LineColor", Settings::PlayerESP::LineColor);
    Settings::PlayerESP::LineThickness = ReadFloat(playerESP, "LineThickness", 2.f, .1f, 10.f);
    Settings::PlayerESP::HighlightHitPlayers = ReadBool(playerESP, "HighlightHitPlayers", true);
    LoadColor(playerESP, "LineColorHit", Settings::PlayerESP::LineColorHit);

    Settings::PlayerESP::FilledBox = ReadBool(playerESP, "FilledBox", true);
    LoadColor(playerESP, "FilledBoxTopColor", Settings::PlayerESP::FilledBoxTopColor);
    LoadColor(playerESP, "FilledBoxBottomColor", Settings::PlayerESP::FilledBoxBottomColor);
  }

  if (IsValidObject(j, "DebugHUD"))
  {
    const auto &debugHUD = j["DebugHUD"];
    Settings::DebugHUD::Enabled = ReadBool(debugHUD, "Enabled", false);
    Settings::DebugHUD::Key = ReadKey(debugHUD);
    Settings::DebugHUD::MaxGraphSize = ReadInt(debugHUD, "MaxGraphSize", 25, 1, 1000);
  }

  if (IsValidObject(j, "InfoDock"))
  {
    const auto &infoDock = j["InfoDock"];
    Settings::InfoDock::Enabled = ReadBool(infoDock, "Enabled", false);
    Settings::InfoDock::Key = ReadKey(infoDock);
    Settings::InfoDock::ShowFPS = ReadBool(infoDock, "ShowFPS", true);
    Settings::InfoDock::ShowPing = ReadBool(infoDock, "ShowPing", true);
    Settings::InfoDock::ShowTPS = ReadBool(infoDock, "ShowTPS", true);
    Settings::InfoDock::ShowSpeed = ReadBool(infoDock, "ShowSpeed", true);
    Settings::InfoDock::ShowCoords = ReadBool(infoDock, "ShowCoords", true);
    Settings::InfoDock::ShowUsername = ReadBool(infoDock, "ShowUsername", true);
    Settings::InfoDock::ShowIRLTime = ReadBool(infoDock, "ShowIRLTime", true);
  }

  if (IsValidObject(j, "RightClicker"))
  {
    const auto &rightClicker = j["RightClicker"];
    Settings::RightClicker::Enabled = ReadBool(rightClicker, "Enabled", false);
    Settings::RightClicker::Key = ReadKey(rightClicker);
    Settings::RightClicker::MinCps = ReadInt(rightClicker, "MinCps", 15, 1, 30);
    Settings::RightClicker::MaxCps = ReadInt(rightClicker, "MaxCps", 20, 1, 30);
    FixRange(Settings::RightClicker::MinCps, Settings::RightClicker::MaxCps);
    Settings::RightClicker::BlockOnly = ReadBool(rightClicker, "BlockOnly", false);
    Settings::RightClicker::AllowInInventory = ReadBool(rightClicker, "AllowInventory", false);
    Settings::RightClicker::InventoryMultiplier = ReadFloat(rightClicker, "InventoryMultiplier", 1.f, 1.f, 10.f);

    Settings::RightClicker::AdvancedMode = ReadBool(rightClicker, "AdvancedMode", false);
    Settings::RightClicker::DropChance = ReadFloat(rightClicker, "DropChance", 5.f, 0.f, 20.f);
    Settings::RightClicker::SpikeChance = ReadFloat(rightClicker, "SpikeChance", 8.f, 0.f, 30.f);
    Settings::RightClicker::SpikeMultiplier = ReadFloat(rightClicker, "SpikeMultiplier", 1.3f, 0.f, 3.f);
    Settings::RightClicker::Kurtosis = ReadFloat(rightClicker, "Kurtosis", 1.f, 0.f, 5.f);
    Settings::RightClicker::BurstEnabled = ReadBool(rightClicker, "BurstEnabled", true);
    Settings::RightClicker::BurstChance = ReadFloat(rightClicker, "BurstChance", 15.f, 5.f, 40.f);
  }

  if (IsValidObject(j, "AimAssist"))
  {
    const auto &aimAssist = j["AimAssist"];
    Settings::AimAssist::Enabled = ReadBool(aimAssist, "Enabled", false);
    Settings::AimAssist::Key = ReadKey(aimAssist);
    Settings::AimAssist::Smoothness = ReadFloat(aimAssist, "Smoothness", 15.f, 1.f, 90.f);
    Settings::AimAssist::FOV = ReadFloat(aimAssist, "FOV", 35.f, 5.f, 180.f);
    Settings::AimAssist::LockDistance = ReadFloat(aimAssist, "LockDistance", 4.f, 1.f, 10.f);
    Settings::AimAssist::RandomYaw = ReadFloat(aimAssist, "RandomYaw", 2.f, 0.f, 10.f);
    Settings::AimAssist::RandomPitch = ReadFloat(aimAssist, "RandomPitch", 0.075f, 0.f, 1.f);
    Settings::AimAssist::StrafeAdaptive = ReadBool(aimAssist, "StrafeAdaptive", true);
    Settings::AimAssist::StrafeAdaptiveOffset = ReadFloat(aimAssist, "StrafeAdaptiveOffset", 3.f, 0.f, 15.f);
    Settings::AimAssist::Multipoint = ReadFloat(aimAssist, "Multipoint", 80.f, 0.f, 100.f);
    Settings::AimAssist::TargetPriority = ReadInt(aimAssist, "TargetPriority", 0, 0, IM_ARRAYSIZE(Settings::AimAssist::TargetPriorityList) - 1);
    Settings::AimAssist::WeaponOnly = ReadBool(aimAssist, "WeaponOnly", true);
    Settings::AimAssist::RequireVisibility = ReadBool(aimAssist, "RequireVisibility", true);
    Settings::AimAssist::RequireSprint = ReadBool(aimAssist, "RequireSprint", false);
    Settings::AimAssist::BlockCheck = ReadBool(aimAssist, "BlockCheck", false);
    Settings::AimAssist::IgnoreInvisible = ReadBool(aimAssist, "IgnoreInvisible", true);
    Settings::AimAssist::RequireMousePress = ReadBool(aimAssist, "RequireMousePress", true);
    Settings::AimAssist::RequireMouseMovement = ReadBool(aimAssist, "RequireMouseMovement", false);
    Settings::AimAssist::IgnoreFriends = ReadBool(aimAssist, "IgnoreFriends", true);
    Settings::AimAssist::Feedback = ReadBool(aimAssist, "Feedback", true);
    LoadColor(aimAssist, "FeedbackColor", Settings::AimAssist::FeedbackColor);
    Settings::AimAssist::FOVCircle = ReadBool(aimAssist, "FOVCircle", false);
    LoadColor(aimAssist, "FOVCircleColor", Settings::AimAssist::FOVCircleColor);
  }

  if (IsValidObject(j, "Reach"))
  {
    const auto &reach = j["Reach"];
    Settings::Reach::Enabled = ReadBool(reach, "Enabled", false);
    Settings::Reach::Key = ReadKey(reach);
    Settings::Reach::MinReach = ReadFloat(reach, "MinReach", 3.f, 3.f, 6.f);
    Settings::Reach::MaxReach = ReadFloat(reach, "MaxReach", 3.3f, 3.f, 6.f);
    FixRange(Settings::Reach::MinReach, Settings::Reach::MaxReach);
    Settings::Reach::Chance = ReadFloat(reach, "Chance", 100.f, 0.f, 100.f);
    Settings::Reach::WeaponOnly = ReadBool(reach, "WeaponOnly", false);
    Settings::Reach::HitThroughBlocks = ReadBool(reach, "HitThroughBlocks", false);
    Settings::Reach::RequireMousePress = ReadBool(reach, "RequireMousePress", false);
  }

  if (IsValidObject(j, "ClientBrandChanger"))
  {
    const auto &clientBrandChanger = j["ClientBrandChanger"];
    Settings::ClientBrandChanger::Enabled = ReadBool(clientBrandChanger, "Enabled", false);
    Settings::ClientBrandChanger::Key = ReadKey(clientBrandChanger);
    Settings::ClientBrandChanger::PresetListIndex = ReadInt(clientBrandChanger, "PresetListIndex", 0, 0, 3);

    auto brandIt = clientBrandChanger.find("BrandName");
    std::string brandName = brandIt != clientBrandChanger.end() && brandIt->is_string() ? brandIt->get<std::string>() : "vanilla";
    snprintf(Settings::ClientBrandChanger::BrandName, sizeof(Settings::ClientBrandChanger::BrandName), "%s", brandName.c_str());
  }

  if (IsValidObject(j, "Sprint"))
  {
    const auto &sprint = j["Sprint"];
    Settings::Sprint::Enabled = ReadBool(sprint, "Enabled", false);
    Settings::Sprint::Key = ReadKey(sprint);
  }

  if (IsValidObject(j, "Nametags"))
  {
    const auto &nametags = j["Nametags"];
    Settings::Nametags::Enabled = ReadBool(nametags, "Enabled", false);
    Settings::Nametags::Key = ReadKey(nametags);
    Settings::Nametags::Offset = ReadFloat(nametags, "Offset", 4.f, -20.f, 50.f);
    Settings::Nametags::ShowHealth = ReadBool(nametags, "ShowHealth", true);
    Settings::Nametags::ShowDistance = ReadBool(nametags, "ShowDistance", true);
    LoadColor(nametags, "BackgroundColor", Settings::Nametags::BackgroundColor);
    LoadColor(nametags, "TextColor", Settings::Nametags::TextColor);
    LoadColor(nametags, "LineColor", Settings::Nametags::LineColor);
    LoadColor(nametags, "LineColorFriends", Settings::Nametags::LineColorFriends);
    Settings::Nametags::HighlightHitPlayers = ReadBool(nametags, "HighlightHitPlayers", true);
    LoadColor(nametags, "LineColorHit", Settings::Nametags::LineColorHit);
  }

  if (IsValidObject(j, "AutoWeapon"))
  {
    const auto &autoWeapon = j["AutoWeapon"];
    Settings::AutoWeapon::Enabled = ReadBool(autoWeapon, "Enabled", false);
    Settings::AutoWeapon::Key = ReadKey(autoWeapon);
  }

  if (IsValidObject(j, "Spinner"))
  {
    const auto &spinner = j["Spinner"];
    Settings::Spinner::Enabled = ReadBool(spinner, "Enabled", false);
    Settings::Spinner::Key = ReadKey(spinner);
    Settings::Spinner::Speed = ReadFloat(spinner, "Speed", 720.f, 30.f, 2000.f);
    Settings::Spinner::Reverse = ReadBool(spinner, "Reverse", false);
    Settings::Spinner::SpinHead = ReadBool(spinner, "SpinHead", true);
    Settings::Spinner::ServerSide = ReadBool(spinner, "ServerSide", false);
  }

  if (IsValidObject(j, "Watermark"))
  {
    const auto &watermark = j["Watermark"];
    Settings::Watermark::Enabled = ReadBool(watermark, "Enabled", true);
    Settings::Watermark::Key = ReadKey(watermark);
    Settings::Watermark::ShowVersion = ReadBool(watermark, "ShowVersion", true);
  }

  for (size_t i = 0; i < Modules::m_modules.size() && i < wasEnabled.size(); i++)
  {
    const std::unique_ptr<ModuleBase> &module = Modules::m_modules[i];
    if (module->IsEnabled() != wasEnabled[i])
      module->SetEnabled(module->IsEnabled());
  }

  return true;
}

bool Sponge::Config::SaveSettingsToJson(json &j)
{
  j["Style"] = {
      {"Lowercase", Settings::Style::Lowercase},
      {"WindowRounding", Settings::Style::WindowRounding},
      {"HudRounding", Settings::Style::HudRounding}};

  SaveColor(j["Style"], "AccentColor", Settings::Style::AccentColor);
  SaveColor(j["Style"], "AccentColor2", Settings::Style::AccentColor2);
  SaveColor(j["Style"], "BackgroundColor", Settings::Style::BackgroundColor);
  SaveColor(j["Style"], "HudBackgroundColor", Settings::Style::HudBackgroundColor);
  SaveColor(j["Style"], "TextColor", Settings::Style::TextColor);
  SaveColor(j["Style"], "GreenColor", Settings::Style::GreenColor);
  SaveColor(j["Style"], "RedColor", Settings::Style::RedColor);

  j["Weapons"] = json::array();
  for (int i = 0; i < Settings::Weapons::MaxItems && Settings::Weapons::Items[i][0] != '\0'; i++)
    j["Weapons"].push_back(std::string(Settings::Weapons::Items[i]));

  j["LeftClicker"] = {
      {"Enabled", Settings::LeftClicker::Enabled},
      {"Key", Settings::LeftClicker::Key},
      {"MinCps", Settings::LeftClicker::MinCps},
      {"MaxCps", Settings::LeftClicker::MaxCps},
      {"BlockCheck", Settings::LeftClicker::BlockCheck},
      {"AutoBlock", Settings::LeftClicker::AutoBlock},
      {"WeaponOnly", Settings::LeftClicker::WeaponOnly},
      {"AllowInventory", Settings::LeftClicker::AllowInInventory},
      {"InventoryMultiplier", Settings::LeftClicker::InventoryMultiplier},
      {"AdvancedMode", Settings::LeftClicker::AdvancedMode},
      {"DropChance", Settings::LeftClicker::DropChance},
      {"SpikeChance", Settings::LeftClicker::SpikeChance},
      {"SpikeMultiplier", Settings::LeftClicker::SpikeMultiplier},
      {"Kurtosis", Settings::LeftClicker::Kurtosis},
      {"BurstEnabled", Settings::LeftClicker::BurstEnabled},
      {"BurstChance", Settings::LeftClicker::BurstChance}};

  j["NoRightClickDelay"] = {
      {"Enabled", Settings::NoRightClickDelay::Enabled},
      {"Key", Settings::NoRightClickDelay::Key}};

  j["PlayerESP"] = {
      {"Enabled", Settings::PlayerESP::Enabled},
      {"Key", Settings::PlayerESP::Key},
      {"ShowHealth", Settings::PlayerESP::ShowHealth},
      {"BoxType", Settings::PlayerESP::BoxType},
      {"LineThickness", Settings::PlayerESP::LineThickness},
      {"HighlightHitPlayers", Settings::PlayerESP::HighlightHitPlayers},
      {"FilledBox", Settings::PlayerESP::FilledBox}};

  SaveColor(j["PlayerESP"], "LineColor", Settings::PlayerESP::LineColor);
  SaveColor(j["PlayerESP"], "LineColorHit", Settings::PlayerESP::LineColorHit);
  SaveColor(j["PlayerESP"], "FilledBoxTopColor", Settings::PlayerESP::FilledBoxTopColor);
  SaveColor(j["PlayerESP"], "FilledBoxBottomColor", Settings::PlayerESP::FilledBoxBottomColor);

  j["DebugHUD"] = {
      {"Enabled", Settings::DebugHUD::Enabled},
      {"Key", Settings::DebugHUD::Key},
      {"MaxGraphSize", Settings::DebugHUD::MaxGraphSize}};

  j["InfoDock"] = {
      {"Enabled", Settings::InfoDock::Enabled},
      {"Key", Settings::InfoDock::Key},
      {"ShowFPS", Settings::InfoDock::ShowFPS},
      {"ShowPing", Settings::InfoDock::ShowPing},
      {"ShowTPS", Settings::InfoDock::ShowTPS},
      {"ShowSpeed", Settings::InfoDock::ShowSpeed},
      {"ShowCoords", Settings::InfoDock::ShowCoords},
      {"ShowUsername", Settings::InfoDock::ShowUsername},
      {"ShowIRLTime", Settings::InfoDock::ShowIRLTime}};

  j["RightClicker"] = {
      {"Enabled", Settings::RightClicker::Enabled},
      {"Key", Settings::RightClicker::Key},
      {"MinCps", Settings::RightClicker::MinCps},
      {"MaxCps", Settings::RightClicker::MaxCps},
      {"BlockOnly", Settings::RightClicker::BlockOnly},
      {"AllowInventory", Settings::RightClicker::AllowInInventory},
      {"InventoryMultiplier", Settings::RightClicker::InventoryMultiplier},
      {"AdvancedMode", Settings::RightClicker::AdvancedMode},
      {"DropChance", Settings::RightClicker::DropChance},
      {"SpikeChance", Settings::RightClicker::SpikeChance},
      {"SpikeMultiplier", Settings::RightClicker::SpikeMultiplier},
      {"Kurtosis", Settings::RightClicker::Kurtosis},
      {"BurstEnabled", Settings::RightClicker::BurstEnabled},
      {"BurstChance", Settings::RightClicker::BurstChance}};

  j["AimAssist"] = {
      {"Enabled", Settings::AimAssist::Enabled},
      {"Key", Settings::AimAssist::Key},
      {"Smoothness", Settings::AimAssist::Smoothness},
      {"FOV", Settings::AimAssist::FOV},
      {"LockDistance", Settings::AimAssist::LockDistance},
      {"RandomYaw", Settings::AimAssist::RandomYaw},
      {"RandomPitch", Settings::AimAssist::RandomPitch},
      {"StrafeAdaptive", Settings::AimAssist::StrafeAdaptive},
      {"StrafeAdaptiveOffset", Settings::AimAssist::StrafeAdaptiveOffset},
      {"Multipoint", Settings::AimAssist::Multipoint},
      {"TargetPriority", Settings::AimAssist::TargetPriority},
      {"WeaponOnly", Settings::AimAssist::WeaponOnly},
      {"RequireVisibility", Settings::AimAssist::RequireVisibility},
      {"RequireSprint", Settings::AimAssist::RequireSprint},
      {"BlockCheck", Settings::AimAssist::BlockCheck},
      {"IgnoreInvisible", Settings::AimAssist::IgnoreInvisible},
      {"RequireMousePress", Settings::AimAssist::RequireMousePress},
      {"RequireMouseMovement", Settings::AimAssist::RequireMouseMovement},
      {"IgnoreFriends", Settings::AimAssist::IgnoreFriends},
      {"Feedback", Settings::AimAssist::Feedback},
      {"FOVCircle", Settings::AimAssist::FOVCircle}};

  SaveColor(j["AimAssist"], "FeedbackColor", Settings::AimAssist::FeedbackColor);
  SaveColor(j["AimAssist"], "FOVCircleColor", Settings::AimAssist::FOVCircleColor);

  j["Reach"] = {
      {"Enabled", Settings::Reach::Enabled},
      {"Key", Settings::Reach::Key},
      {"MinReach", Settings::Reach::MinReach},
      {"MaxReach", Settings::Reach::MaxReach},
      {"Chance", Settings::Reach::Chance},
      {"WeaponOnly", Settings::Reach::WeaponOnly},
      {"HitThroughBlocks", Settings::Reach::HitThroughBlocks},
      {"RequireMousePress", Settings::Reach::RequireMousePress}};

  j["ClientBrandChanger"] = {
      {"Enabled", Settings::ClientBrandChanger::Enabled},
      {"Key", Settings::ClientBrandChanger::Key},
      {"PresetListIndex", Settings::ClientBrandChanger::PresetListIndex},
      {"BrandName", std::string(Settings::ClientBrandChanger::BrandName)}};

  j["Sprint"] = {
      {"Enabled", Settings::Sprint::Enabled},
      {"Key", Settings::Sprint::Key}};

  j["Nametags"] = {
      {"Enabled", Settings::Nametags::Enabled},
      {"Key", Settings::Nametags::Key},
      {"Offset", Settings::Nametags::Offset},
      {"ShowHealth", Settings::Nametags::ShowHealth},
      {"ShowDistance", Settings::Nametags::ShowDistance},
      {"HighlightHitPlayers", Settings::Nametags::HighlightHitPlayers}};

  SaveColor(j["Nametags"], "BackgroundColor", Settings::Nametags::BackgroundColor);
  SaveColor(j["Nametags"], "TextColor", Settings::Nametags::TextColor);
  SaveColor(j["Nametags"], "LineColor", Settings::Nametags::LineColor);
  SaveColor(j["Nametags"], "LineColorFriends", Settings::Nametags::LineColorFriends);
  SaveColor(j["Nametags"], "LineColorHit", Settings::Nametags::LineColorHit);

  j["AutoWeapon"] = {
      {"Enabled", Settings::AutoWeapon::Enabled},
      {"Key", Settings::AutoWeapon::Key}};

  j["Spinner"] = {
      {"Enabled", Settings::Spinner::Enabled},
      {"Key", Settings::Spinner::Key},
      {"Speed", Settings::Spinner::Speed},
      {"Reverse", Settings::Spinner::Reverse},
      {"SpinHead", Settings::Spinner::SpinHead},
      {"ServerSide", Settings::Spinner::ServerSide}};

  j["Watermark"] = {
      {"Enabled", Settings::Watermark::Enabled},
      {"Key", Settings::Watermark::Key},
      {"ShowVersion", Settings::Watermark::ShowVersion}};

  return true;
}

bool Sponge::Config::SaveColor(json &j, std::string key, float *ptr)
{
  j[key] = {
      {"R", ptr[0]},
      {"G", ptr[1]},
      {"B", ptr[2]},
      {"A", ptr[3]},
  };

  return true;
}

bool Sponge::Config::LoadColor(const json &j, std::string key, float *ptr)
{
  if (IsValidObject(j, key))
  {
    const auto &colorObj = j[key];
    ptr[0] = ReadFloat(colorObj, "R", 1.f, 0.f, 1.f);
    ptr[1] = ReadFloat(colorObj, "G", 1.f, 0.f, 1.f);
    ptr[2] = ReadFloat(colorObj, "B", 1.f, 0.f, 1.f);
    ptr[3] = ReadFloat(colorObj, "A", 1.f, 0.f, 1.f);
  }

  return true;
}