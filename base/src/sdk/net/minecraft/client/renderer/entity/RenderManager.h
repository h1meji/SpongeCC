#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "util/geometry.h"

class RenderManager
{
public:
  RenderManager() {};
  RenderManager(jobject instance) : m_instance(instance)
  {
    if (instance != nullptr)
    {
      m_instance = Sponge::Java::Env()->NewGlobalRef(instance);
      Sponge::Java::Env()->DeleteLocalRef(instance);
    }
  };

  ~RenderManager()
  {
    if (m_instance != nullptr)
    {
      Sponge::Java::Env()->DeleteGlobalRef(m_instance);
      m_instance = nullptr;
    }
  }

  jobject GetInstance() { return m_instance; }

  double GetRenderPosX()
  {
    if (this->GetInstance() == nullptr)
      return 0.0;

    CFieldID renderPosXF = Sponge::Java::mapper->GetFieldID("RenderManager", "renderPosX");
    return Sponge::Java::mapper->GetField<double>(renderPosXF, m_instance);
  }

  double GetRenderPosY()
  {
    if (this->GetInstance() == nullptr)
      return 0.0;

    CFieldID renderPosYF = Sponge::Java::mapper->GetFieldID("RenderManager", "renderPosY");
    return Sponge::Java::mapper->GetField<double>(renderPosYF, m_instance);
  }

  double GetRenderPosZ()
  {
    if (this->GetInstance() == nullptr)
      return 0.0;

    CFieldID renderPosZF = Sponge::Java::mapper->GetFieldID("RenderManager", "renderPosZ");
    return Sponge::Java::mapper->GetField<double>(renderPosZF, m_instance);
  }

  Vector3 GetRenderPos()
  {
    return Vector3(static_cast<float>(GetRenderPosX()), static_cast<float>(GetRenderPosY()), static_cast<float>(GetRenderPosZ()));
  }

  double GetViewerPosX()
  {
    if (this->GetInstance() == nullptr)
      return 0.0;

    CFieldID viewerPosXF = Sponge::Java::mapper->GetFieldID("RenderManager", "viewerPosX");
    return Sponge::Java::mapper->GetField<double>(viewerPosXF, m_instance);
  }

  double GetViewerPosY()
  {
    if (this->GetInstance() == nullptr)
      return 0.0;

    CFieldID viewerPosYF = Sponge::Java::mapper->GetFieldID("RenderManager", "viewerPosY");
    return Sponge::Java::mapper->GetField<double>(viewerPosYF, m_instance);
  }

  double GetViewerPosZ()
  {
    if (this->GetInstance() == nullptr)
      return 0.0;

    CFieldID viewerPosZF = Sponge::Java::mapper->GetFieldID("RenderManager", "viewerPosZ");
    return Sponge::Java::mapper->GetField<double>(viewerPosZF, m_instance);
  }

  Vector3 GetViewerPos()
  {
    return Vector3(static_cast<float>(GetViewerPosX()), static_cast<float>(GetViewerPosY()), static_cast<float>(GetViewerPosZ()));
  }

private:
  jobject m_instance = nullptr;
};