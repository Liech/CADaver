#pragma once

#include "Core/BulkView/SelectionViewRAII.h"

#include <functional>

// In-process zero-copy SelectionViewRAII backed directly by a SelectionEntry in Database.
class LocalSelectionViewRAII : public SelectionViewRAII
{
  public:
    LocalSelectionViewRAII(const CADacomb::GUID& assetGuid, const SelectionEntry& entry);
    virtual ~LocalSelectionViewRAII();

    const SelectionEntry& get() const override;

  private:
    std::reference_wrapper<const SelectionEntry> entry;
};
