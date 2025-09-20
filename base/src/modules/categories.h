#pragma once

#include <string>

namespace Sponge::Modules
{
  enum class Category
  {
    COMBAT,
    VISUAL,
    UTIL
  };

  inline std::string CategoryToString(Category category)
  {
    switch (category)
    {
    case Category::COMBAT:
      return "Combat";
    case Category::VISUAL:
      return "Visual";
    case Category::UTIL:
      return "Utils";
    default:
      return "Unkown";
    }

    return "Unkown";
  }
}