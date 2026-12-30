#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Kaleidoscopic icosahedral IFS fractal SDF preset.
class KaleidoscopicIcosahedralPreset final : public FunctionAssetPreset
{
  public:
    KaleidoscopicIcosahedralPreset();
    virtual ~KaleidoscopicIcosahedralPreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
