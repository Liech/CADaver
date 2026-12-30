#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Sierpinski tetrahedron plane-folding fractal SDF preset.
class SierpinskiTetrahedronPreset final : public FunctionAssetPreset
{
  public:
    SierpinskiTetrahedronPreset();
    virtual ~SierpinskiTetrahedronPreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
