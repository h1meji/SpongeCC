#include "config.h"
#include "pch.h"

#include <shlobj.h>
#include <fstream>

#include "util/logger.h"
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

std::vector<std::string> Sponge::Config::GetConfigList()
{
  std::vector<std::string> configs;
  std::string path = GetConfigPath();

  if (path == "")
    return configs;

  std::error_code ec;
  std::filesystem::directory_iterator it(path, ec), end;
  for (; !ec && it != end; it.increment(ec))
  {
    const std::filesystem::path &file = it->path();
    if (file.extension() != FILE_SUFFIX)
      continue;

    try
    {
      configs.push_back(file.stem().string());
    }
    catch (const std::exception &)
    {
    }
  }

  return configs;
}

bool Sponge::Config::LoadConfig(int index)
{
  std::vector<std::string> configs = GetConfigList();
  if (index < 0 || index >= static_cast<int>(configs.size()))
  {
    LOG_ERROR("Failed to load config '%d', index out of range", index);
    return false;
  }

  std::string name = configs[index];
  std::ifstream file(std::filesystem::path(GetConfigPath()) / name.append(FILE_SUFFIX));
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

  return true;
}

bool Sponge::Config::SaveConfig(std::string name)
{
  json j;
  if (!SaveSettingsToJson(j))
    return false;

  std::ofstream file(std::filesystem::path(GetConfigPath()) / name.append(FILE_SUFFIX));
  if (!file.is_open())
  {
    LOG_ERROR("Failed to save config '%s', cannot open config file", name.c_str());
    return false;
  }

  file << j.dump();
  file.close();

  return true;
}

bool Sponge::Config::RemoveConfig(int index)
{
  std::vector<std::string> configs = GetConfigList();
  if (index < 0 || index >= static_cast<int>(configs.size()))
  {
    LOG_ERROR("Failed to load config '%d', index out of range", index);
    return false;
  }

  std::string name = configs[index];
  std::string file = (std::filesystem::path(GetConfigPath()) / (name + FILE_SUFFIX)).string();

  std::error_code ec;
  if (!std::filesystem::remove(file, ec))
  {
    LOG_ERROR("Failed to remove config '%s': %s", name.c_str(), ec.message().c_str());
    return false;
  }
  return true;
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
  if (IsValidObject(j, "LeftClicker"))
  {
    const auto &leftClicker = j["LeftClicker"];
    Settings::LeftClicker::Enabled = ReadBool(leftClicker, "Enabled", false);
    Settings::LeftClicker::Key = ReadKey(leftClicker);
    Settings::LeftClicker::MinCps = ReadInt(leftClicker, "MinCps", 15, 1, 30);
    Settings::LeftClicker::MaxCps = ReadInt(leftClicker, "MaxCps", 20, 1, 30);
    FixRange(Settings::LeftClicker::MinCps, Settings::LeftClicker::MaxCps);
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
    Settings::PlayerESP::ShowName = ReadBool(playerESP, "ShowName", true);
    Settings::PlayerESP::ShowHealth = ReadBool(playerESP, "ShowHealth", true);
  }

  return true;
}

bool Sponge::Config::SaveSettingsToJson(json &j)
{
  j["LeftClicker"] = {
      {"Enabled", Settings::LeftClicker::Enabled},
      {"Key", Settings::LeftClicker::Key},
      {"MinCps", Settings::LeftClicker::MinCps},
      {"MaxCps", Settings::LeftClicker::MaxCps}};

  j["NoRightClickDelay"] = {
      {"Enabled", Settings::NoRightClickDelay::Enabled},
      {"Key", Settings::NoRightClickDelay::Key}};

  j["PlayerESP"] = {
      {"Enabled", Settings::PlayerESP::Enabled},
      {"Key", Settings::PlayerESP::Key},
      {"ShowName", Settings::PlayerESP::ShowName},
      {"ShowHealth", Settings::PlayerESP::ShowHealth}};

  return true;
}