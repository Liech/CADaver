#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Classic Mandelbox escape-time fractal SDF preset.
class MandelboxFractalPreset final : public FunctionAssetPreset
{
  public:
    MandelboxFractalPreset();
    virtual ~MandelboxFractalPreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
