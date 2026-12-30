#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Apollonian gasket 3D sphere-packing fractal SDF preset.
class ApollonianGasketPreset final : public FunctionAssetPreset
{
  public:
    ApollonianGasketPreset();
    virtual ~ApollonianGasketPreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
