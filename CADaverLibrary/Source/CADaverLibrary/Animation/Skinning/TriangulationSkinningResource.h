#pragma once

#include "CADacomb/Simulation/Animation/Skinning/TriangulationSkinning.h"
#include "Core/Database/Asset.h"

#include <string>

// Headless resource bridging per-vertex skinning weights between a TriangulationAsset and a SkeletonAsset.
class TriangulationSkinningResource : public Asset
{
  public:
    TriangulationSkinningResource();
    virtual ~TriangulationSkinningResource();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    bool                                                     canConnect(const CADacomb::SceneGraph::PortConnection& connection, const CADacomb::Scene::Asset& otherAsset) const override;
    size_t                                                   getSizeInBytes() const override;
    bool                                                     hasVisualRepresentation() const override;

    const CADacomb::Animation::TriangulationSkinning& getSkinning() const;
    CADacomb::Animation::TriangulationSkinning&       getSkinning();
    void                                              setSkinning(const CADacomb::Animation::TriangulationSkinning& skinning);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    CADacomb::Animation::TriangulationSkinning skinning;
};
