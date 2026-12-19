#pragma once

#include "CADacomb/Math/Interpolation/ColorTable.h"
#include "Core/Database/Asset.h"

#include <string>

// Headless resource storing a CADacomb::Interpolation::ColorTable for multi-colored volumetric assets.
class ColorTableResource : public Asset
{
  public:
    ColorTableResource();
    virtual ~ColorTableResource();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    size_t                                                   getSizeInBytes() const override;

    const CADacomb::Interpolation::ColorTable& getColorTable() const;
    void                                       setColorTable(const CADacomb::Interpolation::ColorTable& newColorTable);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    CADacomb::Interpolation::ColorTable colorTable;
};
