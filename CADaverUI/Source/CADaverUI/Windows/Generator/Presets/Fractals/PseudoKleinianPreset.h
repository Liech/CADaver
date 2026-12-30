#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Pseudo-Kleinian box-fold and sphere-inversion fractal SDF preset.
class PseudoKleinianPreset final : public FunctionAssetPreset
{
  public:
    PseudoKleinianPreset();
    virtual ~PseudoKleinianPreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
