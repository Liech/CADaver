#pragma once

#include "CADacomb/Math/Interpolation/Gradient.h"
#include "Core/Database/Asset.h"

#include <string>

// Headless asset wrapping a CADacomb::Interpolation::Gradient scalar curve.
class GradientAsset final : public Asset
{
  public:
    GradientAsset();
    virtual ~GradientAsset();

    std::string getType() const override;
    std::string getDescription() const override;
    size_t      getSizeInBytes() const override;
    bool        hasVisualRepresentation() const override;

    const CADacomb::Interpolation::Gradient& getGradient() const;
    void                                     setGradient(const CADacomb::Interpolation::Gradient& newGradient);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

    static std::string                                 interpolationToString(CADacomb::Interpolation::InterpolationCurve curve);
    static CADacomb::Interpolation::InterpolationCurve interpolationFromString(const std::string& value);

  private:
    CADacomb::Interpolation::Gradient gradient;
};
