#pragma once

#include <string>
#include <vector>

namespace Sponge::Modules
{
  enum class Category
  {
    COMBAT,
    VISUAL,
    MOVEMENT,
    UTIL,
    HUD,
  };

  inline std::string CategoryToString(Category category)
  {
    switch (category)
    {
    case Category::COMBAT:
      return "Combat";
    case Category::VISUAL:
      return "Visual";
    case Category::MOVEMENT:
      return "Movement";
    case Category::UTIL:
      return "Utils";
    case Category::HUD:
      return "HUD";
    default:
      return "Unkown";
    }

    return "Unkown";
  }

  inline std::vector<Category> GetCategories()
  {
    return {Category::COMBAT, Category::VISUAL, Category::MOVEMENT, Category::UTIL, Category::HUD};
  }
}