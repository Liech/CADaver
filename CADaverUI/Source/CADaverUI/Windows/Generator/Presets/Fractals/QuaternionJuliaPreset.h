#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// 3D slice of a 4D quaternion Julia set fractal SDF preset.
class QuaternionJuliaPreset final : public FunctionAssetPreset
{
  public:
    QuaternionJuliaPreset();
    virtual ~QuaternionJuliaPreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
