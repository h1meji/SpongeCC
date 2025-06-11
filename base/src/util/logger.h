#pragma once

#include <cstdarg>

#include <iostream>
#include <string>

#include <windows.h>

#include "sponge.h"

#include "util/strings.h"

namespace Logger
{
  enum class Level
  {
    DEBUG,
    INFO,
    WARN,
    ERR
  };

#ifndef NDEBUG
  inline FILE *m_out = nullptr;
  inline FILE *m_err = nullptr;
#endif

  inline bool Initialize()
  {
#ifndef NDEBUG
    AllocConsole();

    char *title = Strings::Concat(Sponge::ClientName, " (");
    title = Strings::Concat(title, Sponge::ClientVersion);
    title = Strings::Concat(title, ")");
    SetConsoleTitleA(title);

    freopen_s(&m_out, "CONOUT$", "w", stdout);
    freopen_s(&m_err, "CONOUT$", "w", stderr);

    std::cout << ">>> " << Sponge::ClientName << " <<<\n"
              << std::endl;
#endif
    return true;
  }

  inline void Shutdown()
  {
#ifndef NDEBUG
    if (m_out)
      fclose(m_out);
    if (m_err)
      fclose(m_err);
    FreeConsole();
#endif
  }

  inline std::string GetTimestamp()
  {
    std::time_t now = std::time(nullptr);
    struct tm timeInfo;
    localtime_s(&timeInfo, &now);
    char buffer[80];
    std::strftime(buffer, sizeof(buffer), "%d/%m/%Y %H:%M:%S", &timeInfo);
    return buffer;
  }

  inline std::string LevelToString(Level level)
  {
    switch (level)
    {
    case Level::DEBUG:
      return "d";
    case Level::INFO:
      return "i";
    case Level::WARN:
      return "*";
    case Level::ERR:
      return "!";
    default:
      return "?";
    }
  }

  inline void Log(Level level, const char *format, ...)
  {
#ifndef NDEBUG
    va_list args;
    va_start(args, format);
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    std::cout << "[" << GetTimestamp() << "] [" << LevelToString(level) << "] " << buffer << "\n";
#endif
  }

}

#define LOG_DEBUG(message, ...) Logger::Log(Logger::Level::DEBUG, message, ##__VA_ARGS__)
#define LOG_INFO(message, ...) Logger::Log(Logger::Level::INFO, message, ##__VA_ARGS__)
#define LOG_WARNING(message, ...) Logger::Log(Logger::Level::WARN, message, ##__VA_ARGS__)
#define LOG_ERROR(message, ...) Logger::Log(Logger::Level::ERR, message, ##__VA_ARGS__)