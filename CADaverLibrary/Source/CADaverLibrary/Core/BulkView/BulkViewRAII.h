#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Database/Asset.h"

#include <atomic>

// Scoped read-only RAII view into a single database Asset, tracking live active views.
class BulkViewRAII
{
  public:
    explicit BulkViewRAII(const CADacomb::GUID& assetGuid);
    virtual ~BulkViewRAII();

    BulkViewRAII(const BulkViewRAII&)            = delete;
    BulkViewRAII& operator=(const BulkViewRAII&) = delete;

    virtual const Asset& get() const = 0;

    template<typename T>
    const T& get() const
    {
        return dynamic_cast<const T&>(get());
    }

    template<typename T>
    bool isType() const
    {
        return dynamic_cast<const T*>(&get()) != nullptr;
    }

    const CADacomb::GUID& getAssetGuid() const;
    static bool           isInUse();

  private:
    CADacomb::GUID                 assetGuid;
    inline static std::atomic<int> instanceCounter = 0;
};
