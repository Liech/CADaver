#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Torus SDF preset.
class TorusSdfPreset final : public FunctionAssetPreset
{
  public:
    TorusSdfPreset();
    virtual ~TorusSdfPreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
