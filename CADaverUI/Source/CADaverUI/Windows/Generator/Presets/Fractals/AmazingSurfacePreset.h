#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Amazing Surface plane-and-sphere-fold fractal SDF preset.
class AmazingSurfacePreset final : public FunctionAssetPreset
{
  public:
    AmazingSurfacePreset();
    virtual ~AmazingSurfacePreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
