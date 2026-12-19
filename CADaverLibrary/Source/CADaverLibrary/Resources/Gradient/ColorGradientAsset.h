#pragma once

#include "CADacomb/Math/Interpolation/ColorGradient.h"
#include "Core/Database/Asset.h"

#include <string>

// Headless asset wrapping a CADacomb::Interpolation::ColorGradient color ramp.
class ColorGradientAsset : public Asset
{
  public:
    ColorGradientAsset();
    virtual ~ColorGradientAsset();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    size_t                                                   getSizeInBytes() const override;
    bool                                                     hasVisualRepresentation() const override;

    const CADacomb::Interpolation::ColorGradient& getColorGradient() const;
    void                                          setColorGradient(const CADacomb::Interpolation::ColorGradient& newColorGradient);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

    static std::string                                 colorSpaceToString(CADacomb::Interpolation::ColorInterpolation space);
    static CADacomb::Interpolation::ColorInterpolation colorSpaceFromString(const std::string& value);

  private:
    CADacomb::Interpolation::ColorGradient colorGradient;
};
