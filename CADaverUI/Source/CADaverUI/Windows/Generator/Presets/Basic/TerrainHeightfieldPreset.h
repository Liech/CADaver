#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// FBM terrain heightfield SDF preset.
class TerrainHeightfieldPreset final : public FunctionAssetPreset
{
  public:
    TerrainHeightfieldPreset();
    virtual ~TerrainHeightfieldPreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;

  private:
    std::string getNoiseHelper() const;
};
