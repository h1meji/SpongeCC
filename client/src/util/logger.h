#pragma once

#include <chrono>
#include <cstdarg>

#include <iostream>
#include <string>
#include <fstream>
#include <filesystem>
#include <mutex>

#include <windows.h>
#include <shlobj.h>

#include "sponge.h"

#include "config/config.h"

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
  inline std::ofstream m_logFile;

  inline std::mutex log_mtx;
#endif

  inline std::string GetTimestamp()
  {
    std::time_t now = std::time(nullptr);
    struct tm timeInfo;
    localtime_s(&timeInfo, &now);
    char buffer[80];
    std::strftime(buffer, sizeof(buffer), "%d/%m/%Y %H:%M:%S", &timeInfo);
    return buffer;
  }

  inline bool Initialize()
  {
#ifndef NDEBUG
    AllocConsole();

    std::string title = std::string(Sponge::ClientName) + " (" + Sponge::ClientVersion + ")";
    SetConsoleTitleA(title.c_str());

    freopen_s(&m_out, "CONOUT$", "w", stdout);
    freopen_s(&m_err, "CONOUT$", "w", stderr);

    // Open a log file in the documents folder with the name <timestamp>.log
    std::string logsFolderPath = Sponge::Config::GetLogPath();
    if (logsFolderPath != "")
    {
      std::time_t now = std::time(nullptr);
      struct tm timeInfo;
      localtime_s(&timeInfo, &now);
      char buffer[80];
      std::strftime(buffer, sizeof(buffer), "%Y-%m-%d_%H-%M-%S", &timeInfo);

      std::string logFileName = logsFolderPath + "/" + buffer + ".log";
      m_logFile.open(logFileName, std::ios::out | std::ios::app);
      if (!m_logFile.is_open())
      {
        std::cerr << "Failed to open log file: " << logFileName << std::endl;
      }
    }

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

    if (m_logFile.is_open())
    {
      m_logFile.close();
    }
#endif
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
  
#ifndef NDEBUG
  inline void Log(Level level, const char *format, ...)
  {
    std::lock_guard<std::mutex> lock(log_mtx);

    va_list args;
    va_start(args, format);
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    std::string line = "[" + GetTimestamp() + "] [" + LevelToString(level) + "] " + buffer + "\n";
    std::cout << line;

    if (m_logFile.is_open())
    {
      m_logFile << line;

      // flushing every line is slow, but don't lose more than a second of the log in a crash
      static auto lastFlush = std::chrono::steady_clock::time_point{};
      auto now = std::chrono::steady_clock::now();
      if (level >= Level::WARN || now - lastFlush >= std::chrono::seconds(1))
      {
        m_logFile.flush();
        lastFlush = now;
      }
    }
  }
#else
  inline void Log(Level, const char*, ...) {}
#endif

}

#define LOG_DEBUG(message, ...) Logger::Log(Logger::Level::DEBUG, message, ##__VA_ARGS__)
#define LOG_INFO(message, ...) Logger::Log(Logger::Level::INFO, message, ##__VA_ARGS__)
#define LOG_WARNING(message, ...) Logger::Log(Logger::Level::WARN, message, ##__VA_ARGS__)
#define LOG_ERROR(message, ...) Logger::Log(Logger::Level::ERR, message, ##__VA_ARGS__)