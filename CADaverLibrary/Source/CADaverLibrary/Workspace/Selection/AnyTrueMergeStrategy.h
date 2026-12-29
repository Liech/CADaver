#pragma once

#include "CADacomb/Geometry/Volume/MergeStrategy/MergeStrategy.h"

#include <array>

// Merge strategy for boolean SVOs returning true if any child node is true.
class AnyTrueMergeStrategy final : public CADacomb::MergeStrategy<bool>
{
  public:
    AnyTrueMergeStrategy();
    virtual ~AnyTrueMergeStrategy();

    static const AnyTrueMergeStrategy& instance();

    virtual bool merge(const std::array<bool, 8>& inputs) const override;
};
