#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Power-3 Mandelbulb variant fractal SDF preset.
class MandelbulbPower3Preset final : public FunctionAssetPreset
{
  public:
    MandelbulbPower3Preset();
    virtual ~MandelbulbPower3Preset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
