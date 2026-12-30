#pragma once

#include "CADacomb/Geometry/Volume/SVO/SVO.h"
#include "Core/Database/Asset.h"

#include <cstdint>
#include <memory>
#include <string>

// Link-only resource representing 8-bit indexed volumetric voxel geometry (SVO<uint8_t>).
class Voxel8BitResource final : public Asset
{
  public:
    Voxel8BitResource();
    virtual ~Voxel8BitResource();

    std::string getType() const override;
    std::string getDescription() const override;

    uint32_t getDimension() const;
    bool     hasSVO() const;

    const CADacomb::SVO<uint8_t>& getSVO() const;
    CADacomb::SVO<uint8_t>&       getSVO();
    void                          setSVO(std::unique_ptr<CADacomb::SVO<uint8_t>> newSvo);

    size_t getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

  private:
    std::unique_ptr<CADacomb::SVO<uint8_t>> svo;
};
