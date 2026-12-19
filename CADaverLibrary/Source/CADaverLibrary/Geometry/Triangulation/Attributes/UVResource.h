#pragma once

#include "CADacomb/Texture/Mapping/TriangulationUVs.h"
#include "Core/Database/Asset.h"

#include <string>

// Headless resource providing per-face-corner UV coordinates to a matching TriangulationAsset via UVSourcePort.
class UVResource : public Asset
{
  public:
    UVResource();
    virtual ~UVResource();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    bool                                                     canConnect(const CADacomb::SceneGraph::PortConnection& connection, const CADacomb::Scene::Asset& otherAsset) const override;
    size_t                                                   getSizeInBytes() const override;

    const CADacomb::Texture::TriangulationUVs& getUVs() const;
    CADacomb::Texture::TriangulationUVs&       getUVs();
    void                                       setUVs(const CADacomb::Texture::TriangulationUVs& uvs);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    CADacomb::Texture::TriangulationUVs uvs;
};
