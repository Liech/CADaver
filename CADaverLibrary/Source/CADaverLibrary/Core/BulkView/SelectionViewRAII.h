#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Workspace/Selection/SelectionEntry.h"

#include <atomic>

// Scoped read-only RAII view into a single asset's SelectionEntry, tracking live active views.
class SelectionViewRAII
{
  public:
    explicit SelectionViewRAII(const CADacomb::GUID& assetGuid);
    virtual ~SelectionViewRAII();

    SelectionViewRAII(const SelectionViewRAII&)            = delete;
    SelectionViewRAII& operator=(const SelectionViewRAII&) = delete;

    virtual const SelectionEntry& get() const = 0;

    const CADacomb::GUID& getAssetGuid() const;
    static bool           isInUse();

  private:
    CADacomb::GUID                 assetGuid;
    inline static std::atomic<int> instanceCounter = 0;
};
