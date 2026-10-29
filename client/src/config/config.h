#pragma once

#include <string>
#include <vector>
#include <filesystem>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace Sponge
{
  namespace Config
  {
    inline const std::string FILE_SUFFIX = ".config";
    inline const std::string PARENT_FOLDER_NAME = "SpongeCC";

    bool LoadSettingsFromJson(const json &j);
    bool SaveSettingsToJson(json &j);

    //
    // Folder getters
    //
    std::string GetDocumentsPath();
    std::string GetClientParentPath();
    std::string GetConfigPath();
    std::string GetLogPath();

    //
    // Config functions
    //
    struct ConfigInfo
    {
      std::string name;
      std::filesystem::file_time_type modified;
    };

    inline const size_t MAX_NAME_LENGTH = 32;

    // name of the config that was last loaded or saved, empty if none
    inline std::string activeConfig;

    std::vector<ConfigInfo> GetConfigs(); // newest first
    bool IsValidConfigName(const std::string &name, std::string *error = nullptr);
    bool ConfigExists(const std::string &name);

    bool LoadConfig(const std::string &name);
    bool SaveConfig(const std::string &name);
    bool RenameConfig(const std::string &from, const std::string &to);
    bool DeleteConfig(const std::string &name);

    // Snapshot of the settings at startup, used by ResetToDefaults.
    void CaptureDefaults();
    bool ResetToDefaults();

    //
    // Friends functions
    //

    //
    // Helper functions
    //
    bool IsValidObject(const json &j, std::string key);

    bool SaveColor(json &j, std::string key, float *ptr);
    bool LoadColor(const json &j, std::string key, float *ptr);
  }
}