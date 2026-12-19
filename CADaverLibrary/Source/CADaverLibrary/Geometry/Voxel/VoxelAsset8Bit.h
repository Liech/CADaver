#pragma once

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Geometry/Volume/SVO/SVO.h"
#include "Core/Database/Asset.h"

#include <cstdint>
#include <memory>
#include <string>

// Headless data asset representing 8-bit indexed volumetric voxel geometry (SVO<uint8_t>).
class VoxelAsset8Bit : public Asset
{
  public:
    VoxelAsset8Bit();
    virtual ~VoxelAsset8Bit();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;

    uint32_t getDimension() const;
    bool     hasSVO() const;

    const CADacomb::SVO<uint8_t>& getSVO() const;
    CADacomb::SVO<uint8_t>&       getSVO();
    void                          setSVO(std::unique_ptr<CADacomb::SVO<uint8_t>> newSvo);

    const CADacomb::AABB3& getAABB() const;
    void                   setAABB(const CADacomb::AABB3& newAABB);

    size_t getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    std::unique_ptr<CADacomb::SVO<uint8_t>> svo;
    CADacomb::AABB3                         aabb;
};
