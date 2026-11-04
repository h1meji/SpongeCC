#include "config.h"
#include "pch.h"

#include <shlobj.h>
#include <fstream>

#include "util/logger.h"
#include "modules/modules.h"
#include "settings.h"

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

  std::string path = (std::filesystem::path(documentsPath) / std::filesystem::path(PARENT_FOLDER_NAME)).string();

  if (!std::filesystem::exists(path))
    std::filesystem::create_directories(path);

  return path;
}

std::string Sponge::Config::GetConfigPath()
{
  std::string clientParentPath = GetClientParentPath();
  if (clientParentPath == "")
    return "";

  std::string path = (std::filesystem::path(clientParentPath) / std::filesystem::path("config")).string();

  if (!std::filesystem::exists(path))
    std::filesystem::create_directories(path);

  return path;
}

std::string Sponge::Config::GetLogPath()
{
  std::string clientParentPath = GetClientParentPath();
  if (clientParentPath == "")
    return "";

  std::string path = (std::filesystem::path(clientParentPath) / std::filesystem::path("logs")).string();

  if (!std::filesystem::exists(path))
    std::filesystem::create_directories(path);

  return path;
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
  for (const std::filesystem::directory_entry &entry : std::filesystem::directory_iterator(path, ec))
  {
    if (!entry.is_regular_file(ec) || entry.path().extension() != FILE_SUFFIX)
      continue;

    configs.push_back(ConfigInfo{entry.path().stem().string(), entry.last_write_time(ec)});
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

  file << j.dump(2);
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
    Settings::Style::Lowercase = style.value("Lowercase", true);
    Settings::Style::WindowRounding = style.value("WindowRounding", 5);
    Settings::Style::HudRounding = style.value("HudRounding", 3);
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
    Settings::LeftClicker::Enabled = leftClicker.value("Enabled", false);
    Settings::LeftClicker::Key = leftClicker.value("Key", 0x0);
    Settings::LeftClicker::MinCps = leftClicker.value("MinCps", 15);
    Settings::LeftClicker::MaxCps = leftClicker.value("MaxCps", 20);
    Settings::LeftClicker::BlockCheck = leftClicker.value("BlockCheck", true);
    Settings::LeftClicker::AutoBlock = leftClicker.value("AutoBlock", false);
    Settings::LeftClicker::WeaponOnly = leftClicker.value("WeaponOnly", false);
    Settings::LeftClicker::AllowInInventory = leftClicker.value("AllowInventory", false);
    Settings::LeftClicker::InventoryMultiplier = leftClicker.value("InventoryMultiplier", 1.f);

    Settings::LeftClicker::AdvancedMode = leftClicker.value("AdvancedMode", false);
    Settings::LeftClicker::DropChance = leftClicker.value("DropChance", 5.f);
    Settings::LeftClicker::SpikeChance = leftClicker.value("SpikeChance", 8.f);
    Settings::LeftClicker::SpikeMultiplier = leftClicker.value("SpikeMultiplier", 1.3f);
    Settings::LeftClicker::Kurtosis = leftClicker.value("Kurtosis", 1.f);
    Settings::LeftClicker::BurstEnabled = leftClicker.value("BurstEnabled", true);
    Settings::LeftClicker::BurstChance = leftClicker.value("BurstChance", 15.f);
  }

  if (IsValidObject(j, "NoRightClickDelay"))
  {
    const auto &noRightClickDelay = j["NoRightClickDelay"];
    Settings::NoRightClickDelay::Enabled = noRightClickDelay.value("Enabled", false);
    Settings::NoRightClickDelay::Key = noRightClickDelay.value("Key", 0x0);
  }

  if (IsValidObject(j, "PlayerESP"))
  {
    const auto &playerESP = j["PlayerESP"];
    Settings::PlayerESP::Enabled = playerESP.value("Enabled", false);
    Settings::PlayerESP::Key = playerESP.value("Key", 0x0);
    Settings::PlayerESP::ShowHealth = playerESP.value("ShowHealth", true);
    Settings::PlayerESP::BoxType = playerESP.value("BoxType", 0);
    LoadColor(playerESP, "LineColor", Settings::PlayerESP::LineColor);
    Settings::PlayerESP::LineThickness = playerESP.value("LineThickness", 2.f);
    Settings::PlayerESP::HighlightHitPlayers = playerESP.value("HighlightHitPlayers", true);
    LoadColor(playerESP, "LineColorHit", Settings::PlayerESP::LineColorHit);

    Settings::PlayerESP::FilledBox = playerESP.value("FilledBox", true);
    LoadColor(playerESP, "FilledBoxTopColor", Settings::PlayerESP::FilledBoxTopColor);
    LoadColor(playerESP, "FilledBoxBottomColor", Settings::PlayerESP::FilledBoxBottomColor);
  }

  if (IsValidObject(j, "DebugHUD"))
  {
    const auto &debugHUD = j["DebugHUD"];
    Settings::DebugHUD::Enabled = debugHUD.value("Enabled", false);
    Settings::DebugHUD::Key = debugHUD.value("Key", 0x0);
    Settings::DebugHUD::MaxGraphSize = debugHUD.value("MaxGraphSize", 25);
  }

  if (IsValidObject(j, "InfoDock"))
  {
    const auto &infoDock = j["InfoDock"];
    Settings::InfoDock::Enabled = infoDock.value("Enabled", false);
    Settings::InfoDock::Key = infoDock.value("Key", 0x0);
    Settings::InfoDock::ShowFPS = infoDock.value("ShowFPS", true);
    Settings::InfoDock::ShowPing = infoDock.value("ShowPing", true);
    Settings::InfoDock::ShowTPS = infoDock.value("ShowTPS", true);
    Settings::InfoDock::ShowSpeed = infoDock.value("ShowSpeed", true);
    Settings::InfoDock::ShowCoords = infoDock.value("ShowCoords", true);
    Settings::InfoDock::ShowUsername = infoDock.value("ShowUsername", true);
    Settings::InfoDock::ShowIRLTime = infoDock.value("ShowIRLTime", true);
  }

  if (IsValidObject(j, "RightClicker"))
  {
    const auto &rightClicker = j["RightClicker"];
    Settings::RightClicker::Enabled = rightClicker.value("Enabled", false);
    Settings::RightClicker::Key = rightClicker.value("Key", 0x0);
    Settings::RightClicker::MinCps = rightClicker.value("MinCps", 15);
    Settings::RightClicker::MaxCps = rightClicker.value("MaxCps", 20);
    Settings::RightClicker::BlockOnly = rightClicker.value("BlockOnly", false);
    Settings::RightClicker::AllowInInventory = rightClicker.value("AllowInventory", false);
    Settings::RightClicker::InventoryMultiplier = rightClicker.value("InventoryMultiplier", 1.f);

    Settings::RightClicker::AdvancedMode = rightClicker.value("AdvancedMode", false);
    Settings::RightClicker::DropChance = rightClicker.value("DropChance", 5.f);
    Settings::RightClicker::SpikeChance = rightClicker.value("SpikeChance", 8.f);
    Settings::RightClicker::SpikeMultiplier = rightClicker.value("SpikeMultiplier", 1.3f);
    Settings::RightClicker::Kurtosis = rightClicker.value("Kurtosis", 1.f);
    Settings::RightClicker::BurstEnabled = rightClicker.value("BurstEnabled", true);
    Settings::RightClicker::BurstChance = rightClicker.value("BurstChance", 15.f);
  }

  if (IsValidObject(j, "AimAssist"))
  {
    const auto &aimAssist = j["AimAssist"];
    Settings::AimAssist::Enabled = aimAssist.value("Enabled", false);
    Settings::AimAssist::Key = aimAssist.value("Key", 0x0);
    Settings::AimAssist::Smoothness = aimAssist.value("Smoothness", 15.f);
    Settings::AimAssist::FOV = aimAssist.value("FOV", 35.f);
    Settings::AimAssist::LockDistance = aimAssist.value("LockDistance", 4.f);
    Settings::AimAssist::RandomYaw = aimAssist.value("RandomYaw", 2.f);
    Settings::AimAssist::RandomPitch = aimAssist.value("RandomPitch", 0.075f);
    Settings::AimAssist::StrafeAdaptive = aimAssist.value("StrafeAdaptive", true);
    Settings::AimAssist::StrafeAdaptiveOffset = aimAssist.value("StrafeAdaptiveOffset", 3.f);
    Settings::AimAssist::Multipoint = aimAssist.value("Multipoint", 80.f);
    Settings::AimAssist::TargetPriority = aimAssist.value("TargetPriority", 0);
    Settings::AimAssist::WeaponOnly = aimAssist.value("WeaponOnly", true);
    Settings::AimAssist::RequireVisibility = aimAssist.value("RequireVisibility", true);
    Settings::AimAssist::RequireSprint = aimAssist.value("RequireSprint", false);
    Settings::AimAssist::BlockCheck = aimAssist.value("BlockCheck", false);
    Settings::AimAssist::IgnoreInvisible = aimAssist.value("IgnoreInvisible", true);
    Settings::AimAssist::RequireMousePress = aimAssist.value("RequireMousePress", true);
    Settings::AimAssist::RequireMouseMovement = aimAssist.value("RequireMouseMovement", false);
    Settings::AimAssist::IgnoreFriends = aimAssist.value("IgnoreFriends", true);
    Settings::AimAssist::Feedback = aimAssist.value("Feedback", true);
    LoadColor(aimAssist, "FeedbackColor", Settings::AimAssist::FeedbackColor);
    Settings::AimAssist::FOVCircle = aimAssist.value("FOVCircle", false);
    LoadColor(aimAssist, "FOVCircleColor", Settings::AimAssist::FOVCircleColor);
  }

  if (IsValidObject(j, "Reach"))
  {
    const auto &reach = j["Reach"];
    Settings::Reach::Enabled = reach.value("Enabled", false);
    Settings::Reach::Key = reach.value("Key", 0x0);
    Settings::Reach::MinReach = reach.value("MinReach", 3.f);
    Settings::Reach::MaxReach = reach.value("MaxReach", 3.3f);
    Settings::Reach::Chance = reach.value("Chance", 100.f);
    Settings::Reach::WeaponOnly = reach.value("WeaponOnly", false);
    Settings::Reach::HitThroughBlocks = reach.value("HitThroughBlocks", false);
    Settings::Reach::RequireMousePress = reach.value("RequireMousePress", false);
  }

  if (IsValidObject(j, "ClientBrandChanger"))
  {
    const auto &clientBrandChanger = j["ClientBrandChanger"];
    Settings::ClientBrandChanger::Enabled = clientBrandChanger.value("Enabled", false);
    Settings::ClientBrandChanger::Key = clientBrandChanger.value("Key", 0x0);
    Settings::ClientBrandChanger::PresetListIndex = std::clamp(clientBrandChanger.value("PresetListIndex", 0), 0, 3);

    std::string brandName = clientBrandChanger.value("BrandName", std::string("vanilla"));
    snprintf(Settings::ClientBrandChanger::BrandName, sizeof(Settings::ClientBrandChanger::BrandName), "%s", brandName.c_str());
  }

  if (IsValidObject(j, "Sprint"))
  {
    const auto &sprint = j["Sprint"];
    Settings::Sprint::Enabled = sprint.value("Enabled", false);
    Settings::Sprint::Key = sprint.value("Key", 0x0);
  }

  if (IsValidObject(j, "Nametags"))
  {
    const auto &nametags = j["Nametags"];
    Settings::Nametags::Enabled = nametags.value("Enabled", false);
    Settings::Nametags::Key = nametags.value("Key", 0x0);
    Settings::Nametags::Offset = nametags.value("Offset", 4.f);
    Settings::Nametags::ShowHealth = nametags.value("ShowHealth", true);
    Settings::Nametags::ShowDistance = nametags.value("ShowDistance", true);
    LoadColor(nametags, "BackgroundColor", Settings::Nametags::BackgroundColor);
    LoadColor(nametags, "TextColor", Settings::Nametags::TextColor);
    LoadColor(nametags, "LineColor", Settings::Nametags::LineColor);
    LoadColor(nametags, "LineColorFriends", Settings::Nametags::LineColorFriends);
    Settings::Nametags::HighlightHitPlayers = nametags.value("HighlightHitPlayers", true);
    LoadColor(nametags, "LineColorHit", Settings::Nametags::LineColorHit);
  }

  if (IsValidObject(j, "Spinner"))
  {
    const auto &spinner = j["Spinner"];
    Settings::Spinner::Enabled = spinner.value("Enabled", false);
    Settings::Spinner::Key = spinner.value("Key", 0x0);
    Settings::Spinner::Speed = spinner.value("Speed", 720.f);
    Settings::Spinner::Reverse = spinner.value("Reverse", false);
    Settings::Spinner::SpinHead = spinner.value("SpinHead", true);
    Settings::Spinner::ServerSide = spinner.value("ServerSide", false);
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

  j["Spinner"] = {
      {"Enabled", Settings::Spinner::Enabled},
      {"Key", Settings::Spinner::Key},
      {"Speed", Settings::Spinner::Speed},
      {"Reverse", Settings::Spinner::Reverse},
      {"SpinHead", Settings::Spinner::SpinHead},
      {"ServerSide", Settings::Spinner::ServerSide}};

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
    ptr[0] = colorObj.value("R", 1.f);
    ptr[1] = colorObj.value("G", 1.f);
    ptr[2] = colorObj.value("B", 1.f);
    ptr[3] = colorObj.value("A", 1.f);
  }

  return true;
}