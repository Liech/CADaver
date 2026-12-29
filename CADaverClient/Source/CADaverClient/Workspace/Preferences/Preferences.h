#pragma once

#include "CADaverClient/Workspace/Preferences/CameraPreferences.h"
#include "CADaverClient/Workspace/Preferences/RenderPreferences.h"
#include "CADaverClient/Workspace/Preferences/SVOPreferences.h"
#include "CADaverClient/Workspace/Preferences/SdfPreferences.h"
#include "CADaverClient/Workspace/Preferences/UIPreferences.h"
#include "Polyglot/Node.h"

#include <cstddef>

#include <nlohmann/json.hpp>
#include <string>

// Headless root container for application preferences, managing serialization to/from JSON.
class Preferences final
{
  public:
    Preferences();
    virtual ~Preferences();

    Polyglot::Node toNode() const;
    void           fromNode(const Polyglot::Node& node);
    Polyglot::Node toAPI() const;

    nlohmann::json toJson() const;
    void           fromJson(const nlohmann::json& jsonObject);

    UIPreferences&       getUIPreferences();
    const UIPreferences& getUIPreferences() const;

    CameraPreferences&       getCameraPreferences();
    const CameraPreferences& getCameraPreferences() const;

    RenderPreferences&       getRenderPreferences();
    const RenderPreferences& getRenderPreferences() const;

    SVOPreferences&       getSVOPreferences();
    const SVOPreferences& getSVOPreferences() const;

    SdfPreferences&       getSdfPreferences();
    const SdfPreferences& getSdfPreferences() const;

    size_t getRevision() const;

  private:
    UIPreferences     uiPreferences;
    CameraPreferences cameraPreferences;
    RenderPreferences renderPreferences;
    SVOPreferences    svoPreferences;
    SdfPreferences    sdfPreferences;
};
