#pragma once

#include <string>

#include "modules/categories.h"

class ModuleBase
{
public:
  virtual ~ModuleBase() = default;
  virtual void Update() = 0;

  virtual void RenderOverlay() = 0;
  virtual void RenderHud() = 0;
  virtual void RenderMenu() = 0;

  virtual bool IsEnabled() = 0;
  virtual void SetEnabled(bool v) = 0;
  virtual bool Toggle() = 0;

  virtual std::string GetName() = 0;
  virtual std::string GetDescription() = 0;
  virtual Sponge::Modules::Category GetCategory() = 0;
  virtual int GetKey() = 0;
  virtual int* GetKeyPtr() = 0;

private:
  std::string m_name;
  std::string m_description;
  Sponge::Modules::Category m_category;
};