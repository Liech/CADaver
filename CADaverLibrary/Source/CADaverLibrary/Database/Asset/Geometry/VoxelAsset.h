#pragma once

#include "CADacomb/Util/AABB3.h"
#include "CADacomb/Volume/SVO/AnySVO.h"
#include "CADacomb/Volume/SVO/Datatype.h"
#include "CADacomb/Volume/SVO/SVO.h"
#include "Database/Asset.h"

#include <cstdint>
#include <memory>
#include <string>

// Headless data asset representing volumetric voxel geometry (bool or uint8_t indexed SVO).
class VoxelAsset : public Asset
{
  public:
    VoxelAsset();
    virtual ~VoxelAsset();

    std::string                                              getType() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;

    CADacomb::Datatype getDatatype() const;
    uint32_t           getDimension() const;
    bool               hasSVO() const;

    const CADacomb::AnySVO&       getAnySVO() const;
    const CADacomb::SVO<bool>&    getSVO() const;
    CADacomb::SVO<bool>&          getSVO();
    const CADacomb::SVO<uint8_t>& getUInt8SVO() const;
    CADacomb::SVO<uint8_t>&       getUInt8SVO();
    void                          setSVO(std::unique_ptr<CADacomb::SVO<bool>> newSvo);
    void                          setSVO(std::unique_ptr<CADacomb::SVO<uint8_t>> newSvo);
    void                          setAnySVO(std::unique_ptr<CADacomb::AnySVO> newSvo);

    const CADacomb::AABB3& getAABB() const;
    void                   setAABB(const CADacomb::AABB3& newAABB);

    size_t getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    std::unique_ptr<CADacomb::AnySVO> svo;
    CADacomb::Datatype                datatype = CADacomb::Datatype::Bool;
    CADacomb::AABB3                   aabb;
};
