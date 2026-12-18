#pragma once

#include "Core/BulkView/BulkViewRAII.h"

#include <memory>

// In-process zero-copy BulkViewRAII backed directly by a shared_ptr<const Asset> from Database.
class LocalBulkViewRAII : public BulkViewRAII
{
  public:
    LocalBulkViewRAII(const CADacomb::GUID& assetGuid, std::shared_ptr<const Asset> asset);
    virtual ~LocalBulkViewRAII();

    const Asset& get() const override;

  private:
    std::shared_ptr<const Asset> asset;
};
