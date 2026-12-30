#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// CSG hollow cube frame SDF preset.
class HollowCubeFramePreset final : public FunctionAssetPreset
{
  public:
    HollowCubeFramePreset();
    virtual ~HollowCubeFramePreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
