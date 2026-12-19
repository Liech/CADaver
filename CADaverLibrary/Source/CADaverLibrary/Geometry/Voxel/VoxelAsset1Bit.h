#pragma once

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Geometry/Volume/SVO/SVO.h"
#include "Core/Database/Asset.h"

#include <cstdint>
#include <memory>
#include <string>

// Headless data asset representing 1-bit binary volumetric voxel geometry (SVO<bool>).
class VoxelAsset1Bit : public Asset
{
  public:
    VoxelAsset1Bit();
    virtual ~VoxelAsset1Bit();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;

    uint32_t getDimension() const;
    bool     hasSVO() const;

    const CADacomb::SVO<bool>& getSVO() const;
    CADacomb::SVO<bool>&       getSVO();
    void                       setSVO(std::unique_ptr<CADacomb::SVO<bool>> newSvo);

    const CADacomb::AABB3& getAABB() const;
    void                   setAABB(const CADacomb::AABB3& newAABB);

    size_t getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    std::unique_ptr<CADacomb::SVO<bool>> svo;
    CADacomb::AABB3                      aabb;
};
