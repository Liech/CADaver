#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Menger sponge recursive box-carving fractal SDF preset.
class MengerSpongePreset final : public FunctionAssetPreset
{
  public:
    MengerSpongePreset();
    virtual ~MengerSpongePreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
