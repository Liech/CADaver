#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Classic power-8 Mandelbulb fractal SDF preset.
class MandelbulbFractalPreset final : public FunctionAssetPreset
{
  public:
    MandelbulbFractalPreset();
    virtual ~MandelbulbFractalPreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
