#pragma once

#include "CADacomb/Formula/FormulaBindings.h"
#include "IO/AssetSaver/AssetSaver.h"

#include <string>

// Saves an SdfAsset to a versioned JSON file or byte stream callback, baking any linked uniform bindings into the exported formula.
class SdfAssetSaver : public AssetSaver
{
  public:
    SdfAssetSaver();
    explicit SdfAssetSaver(const CADacomb::FormulaBindings& bindingsInput);
    virtual ~SdfAssetSaver();

    virtual bool save(const Asset& asset, const Polyglot::Node& destination) const override;

  private:
    static std::string bakeBindingsHelper(const CADacomb::FormulaBindings& bindings);

    CADacomb::FormulaBindings bindings;
};
