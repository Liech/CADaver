#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Hybrid SDF combining a Menger sponge with a gyroid minimal surface.
class GyroidMengerHybridPreset final : public FunctionAssetPreset
{
  public:
    GyroidMengerHybridPreset();
    virtual ~GyroidMengerHybridPreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
