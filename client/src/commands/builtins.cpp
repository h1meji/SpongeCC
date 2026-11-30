#include "commands.h"
#include "pch.h"

#include "config/config.h"
#include "modules/modules.h"
#include "util/keys.h"

#include "sdk/clientCache.h"

namespace
{
  using namespace Sponge;

  // Lowercase without spaces, so "leftclicker" finds "Left Clicker"
  std::string Normalize(const std::string &s)
  {
    std::string out;
    for (unsigned char c : s)
    {
      if (!std::isspace(c))
        out += (char)std::tolower(c);
    }
    return out;
  }

  ModuleBase *FindModule(const std::string &name)
  {
    std::string wanted = Normalize(name);
    for (const std::unique_ptr<ModuleBase> &module : Modules::m_modules)
    {
      if (Normalize(module->GetName()) == wanted)
        return module.get();
    }
    return nullptr;
  }

  // "[LSHIFT]" -> "lshift"
  std::string KeyName(int key)
  {
    if (key <= 0 || key >= (int)IM_ARRAYSIZE(Keys::keys))
      return "none";

    std::string name = Keys::keys[key];
    if (name.size() >= 2 && name.front() == '[' && name.back() == ']')
      name = name.substr(1, name.size() - 2);
    return name;
  }

  // 0 for none, -1 if unknown
  int ParseKey(const std::string &name)
  {
    std::string wanted = Normalize(name);
    if (wanted == "none" || wanted == "0")
      return 0;

    for (int key = 1; key < (int)IM_ARRAYSIZE(Keys::keys); key++)
    {
      if (Normalize(KeyName(key)) == wanted)
        return key;
    }
    return -1;
  }

  void Help(const Commands::Args &args)
  {
    if (!args.empty())
    {
      const Commands::Command *command = Commands::Find(args[0]);
      if (!command)
        return Commands::PrintError("Unknown command '" + args[0] + "'");

      std::string aliases;
      for (const std::string &alias : command->aliases)
        aliases += (aliases.empty() ? "" : ", ") + alias;

      Commands::Print("&f" + std::string(1, Commands::Prefix) + command->name + " " + command->usage + "&7 - " + command->description);
      if (!aliases.empty())
        Commands::Print("Aliases: &f" + aliases);
      return;
    }

    Commands::Print("Commands:");
    for (const Commands::Command &command : Commands::GetCommands())
      Commands::Print("&f" + std::string(1, Commands::Prefix) + command.name + "&7 - " + command.description);
  }

  void Toggle(const Commands::Args &args)
  {
    if (args.empty())
      return Commands::PrintUsage(*Commands::Find("toggle"));

    std::string name;
    for (const std::string &arg : args)
      name += arg;

    ModuleBase *module = FindModule(name);
    if (!module)
      return Commands::PrintError("Unknown module '" + name + "'");

    bool enabled = module->Toggle();
    Commands::Print("&f" + module->GetName() + "&7 " + (enabled ? "&aenabled" : "&cdisabled"));
  }

  void Bind(const Commands::Args &args)
  {
    if (args.empty())
      return Commands::PrintUsage(*Commands::Find("bind"));

    // The module name may have spaces: all arguments naming a module shows its key, otherwise the last one is the key
    std::string name;
    for (const std::string &arg : args)
      name += arg;

    if (ModuleBase *module = FindModule(name))
      return Commands::Print("&f" + module->GetName() + "&7 is bound to &f" + KeyName(module->GetKey()));

    if (args.size() < 2)
      return Commands::PrintError("Unknown module '" + name + "'");

    name.clear();
    for (size_t i = 0; i + 1 < args.size(); i++)
      name += args[i];

    ModuleBase *module = FindModule(name);
    if (!module)
      return Commands::PrintError("Unknown module '" + name + "'");

    int key = ParseKey(args.back());
    if (key < 0)
      return Commands::PrintError("Unknown key '" + args.back() + "'");

    int* keyPtr = module->GetKeyPtr();
    if (keyPtr != nullptr)
    {
      *keyPtr = key;
      Commands::Print("&f" + module->GetName() + "&7 bound to &f" + KeyName(key));
    }
    else
    {
      Commands::Print("&f" + module->GetName() + "&7 has no keybind.");
    }
  }

  void ListModules(const Commands::Args &)
  {
    Commands::Print("Modules:");
    for (const std::unique_ptr<ModuleBase> &module : Modules::m_modules)
    {
      std::string key = module->GetKey() ? " &8[" + KeyName(module->GetKey()) + "]" : "";
      Commands::Print((module->IsEnabled() ? "&a" : "&c") + module->GetName() + key);
    }
  }

  void ConfigCommand(const Commands::Args &args)
  {
    const Commands::Command &self = *Commands::Find("config");
    std::string action = args.empty() ? "list" : Normalize(args[0]);

    if (action == "list")
    {
      std::vector<Config::ConfigInfo> configs = Config::GetConfigs();
      if (configs.empty())
        return Commands::Print("No configs saved yet");

      Commands::Print("Configs:");
      for (const Config::ConfigInfo &config : configs)
        Commands::Print("&f" + config.name + (config.name == Config::activeConfig ? " &a(active)" : ""));
      return;
    }

    // save without a name overwrites the active config
    std::string name = args.size() > 1 ? args[1] : (action == "save" ? Config::activeConfig : "");
    if (name.empty())
      return Commands::PrintUsage(self);

    if (action == "load")
    {
      if (!Config::ConfigExists(name))
        return Commands::PrintError("Config '" + name + "' doesn't exist");
      if (!Config::LoadConfig(name))
        return Commands::PrintError("Failed to load config '" + name + "'");
      Commands::Print("Loaded config &f" + name);
    }
    else if (action == "save")
    {
      std::string error;
      if (!Config::ConfigExists(name) && !Config::IsValidConfigName(name, &error))
        return Commands::PrintError(error);
      if (!Config::SaveConfig(name))
        return Commands::PrintError("Failed to save config '" + name + "'");
      Commands::Print("Saved config &f" + name);
    }
    else if (action == "delete")
    {
      if (!Config::ConfigExists(name))
        return Commands::PrintError("Config '" + name + "' doesn't exist");
      if (!Config::DeleteConfig(name))
        return Commands::PrintError("Failed to delete config '" + name + "'");
      Commands::Print("Deleted config &f" + name);
    }
    else
    {
      Commands::PrintUsage(self);
    }
  }
}

void Sponge::Commands::RegisterBuiltins()
{
  Register({"help", {"h", "?"}, "[command]", "Lists the commands, or shows how to use one.", Help});
  Register({"toggle", {"t"}, "<module>", "Turns a module on or off.", Toggle});
  Register({"bind", {"b"}, "<module> [key|none]", "Shows or sets the key that toggles a module.", Bind});
  Register({"modules", {"mods", "list"}, "", "Lists the modules and whether they're on.", ListModules});
  Register({"config", {"cfg"}, "<list|load|save|delete> [name]", "Manages configs, save without a name overwrites the active one.", ConfigCommand});
}
