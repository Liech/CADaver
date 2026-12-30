#pragma once

#include "Windows/Generator/Presets/FunctionAssetPreset.h"

// Default editable sphere SDF template preset.
class CustomTemplatePreset final : public FunctionAssetPreset
{
  public:
    CustomTemplatePreset();
    virtual ~CustomTemplatePreset();

    virtual std::string       getName() const override;
    virtual CADacomb::Formula getFormula() const override;
};
