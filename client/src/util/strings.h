#pragma once

#include <cctype>
#include <string>
#include <algorithm>

namespace Strings
{
  inline bool ContainsIgnoreCase(const char *str, const char *search)
  {
    std::string strLower = str;
    std::string searchLower = search;

    std::transform(strLower.begin(), strLower.end(), strLower.begin(), ::tolower);
    std::transform(searchLower.begin(), searchLower.end(), searchLower.begin(), ::tolower);

    return strLower.find(searchLower) != std::string::npos;
  }
}