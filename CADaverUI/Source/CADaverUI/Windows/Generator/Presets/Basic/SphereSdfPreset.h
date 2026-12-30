#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Simple sphere SDF preset.
class SphereSdfPreset final : public FunctionAssetPreset
{
  public:
    SphereSdfPreset();
    virtual ~SphereSdfPreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
