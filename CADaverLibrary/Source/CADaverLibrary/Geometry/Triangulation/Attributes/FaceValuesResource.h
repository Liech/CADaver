#pragma once

#include "Core/Database/Asset.h"

#include <cstdint>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

// Headless resource assigning indexed JSON values to triangulation faces with a Lua color mapping script.
class FaceValuesResource : public Asset
{
  public:
    FaceValuesResource();
    virtual ~FaceValuesResource();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    bool                                                     canConnect(const CADacomb::SceneGraph::PortConnection& connection, const CADacomb::Scene::Asset& otherAsset) const override;
    size_t                                                   getSizeInBytes() const override;

    const std::vector<nlohmann::json>& getValues() const;
    void                               setValues(const std::vector<nlohmann::json>& values);

    const std::vector<uint32_t>& getFaceValueIndices() const;
    void                         setFaceValueIndices(const std::vector<uint32_t>& faceValueIndices);

    const nlohmann::json& getMetadata() const;
    void                  setMetadata(const nlohmann::json& metadata);

    const std::string& getLuaScript() const;
    void               setLuaScript(const std::string& luaScript);

    static std::string getDefaultLuaScript();

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    std::vector<nlohmann::json> values;
    std::vector<uint32_t>       faceValueIndices;
    nlohmann::json              metadata;
    std::string                 luaScript;
};
