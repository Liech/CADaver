#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Gyroid minimal surface intersected with a sphere SDF preset.
class GyroidSpherePreset final : public FunctionAssetPreset
{
  public:
    GyroidSpherePreset();
    virtual ~GyroidSpherePreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
