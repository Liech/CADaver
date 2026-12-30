#pragma once

#include "CADacomb/Geometry/Volume/SVO/SVO.h"
#include "Core/Database/Asset.h"

#include <cstdint>
#include <memory>
#include <string>

// Link-only resource representing 1-bit binary volumetric voxel geometry (SVO<bool>).
class Voxel1BitResource final : public Asset
{
  public:
    Voxel1BitResource();
    virtual ~Voxel1BitResource();

    std::string getType() const override;
    std::string getDescription() const override;

    uint32_t getDimension() const;
    bool     hasSVO() const;

    const CADacomb::SVO<bool>& getSVO() const;
    CADacomb::SVO<bool>&       getSVO();
    void                       setSVO(std::unique_ptr<CADacomb::SVO<bool>> newSvo);

    size_t getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

  private:
    std::unique_ptr<CADacomb::SVO<bool>> svo;
};
