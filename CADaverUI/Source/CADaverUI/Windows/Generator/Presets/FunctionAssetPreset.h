#pragma once

#include "CADacomb/Math/Formula/Formula.h"

#include <string>

// Base class representing a named SDF formula preset for FunctionAssetGeneratorWindow.
class FunctionAssetPreset
{
  public:
    FunctionAssetPreset();
    virtual ~FunctionAssetPreset();

    virtual std::string       getName() const    = 0;
    virtual CADacomb::Formula getFormula() const = 0;
};
