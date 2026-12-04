#pragma once

#include "CADacomb/Util/AABB3.h"
#include "CADacomb/Volume/SVO/SVO.h"
#include "Database/Asset.h"

#include <memory>
#include <string>

// Headless data asset representing volumetric voxel geometry.
class VoxelAsset : public Asset
{
  public:
    VoxelAsset();
    virtual ~VoxelAsset();

    std::string                                              getType() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;

    const CADacomb::SVO<bool>& getSVO() const;
    CADacomb::SVO<bool>&       getSVO();
    void                       setSVO(std::unique_ptr<CADacomb::SVO<bool>> svo);

    const CADacomb::AABB3& getAABB() const;
    void                   setAABB(const CADacomb::AABB3& aabb);

    size_t getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::Scene::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore) override;

  private:
    std::unique_ptr<CADacomb::SVO<bool>> svo;
    CADacomb::AABB3                      aabb;
};
