#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// FBM-displaced planet sphere SDF preset.
class NoisyPlanetPreset final : public FunctionAssetPreset
{
  public:
    NoisyPlanetPreset();
    virtual ~NoisyPlanetPreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;

  private:
    std::string getNoiseHelper() const;
};
