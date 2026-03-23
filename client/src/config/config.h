#pragma once

#include <string>
#include <vector>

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
    std::vector<std::string> GetConfigList();
    bool LoadConfig(int index);
    bool SaveConfig(std::string name);
    bool RemoveConfig(int index);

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