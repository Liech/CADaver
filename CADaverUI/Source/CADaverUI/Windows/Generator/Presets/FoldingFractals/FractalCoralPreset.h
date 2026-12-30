#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Organic branching coral IFS fractal SDF preset.
class FractalCoralPreset final : public FunctionAssetPreset
{
  public:
    FractalCoralPreset();
    virtual ~FractalCoralPreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
