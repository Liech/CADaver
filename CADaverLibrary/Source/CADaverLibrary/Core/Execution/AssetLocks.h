#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/AssetAccessRequest.h"
#include "Core/Execution/LockedAssetMetadata.h"

#include <cstddef>
#include <map>
#include <vector>

class Project;

// Tracks active SharedRead and ExclusiveWrite per-asset async locks for GatedDatabase.
class AssetLocks final
{
  public:
    AssetLocks();
    virtual ~AssetLocks();

    static std::vector<AssetAccessRequest> deduplicateRequests(const std::vector<AssetAccessRequest>& rawRequests);

    bool hasConflict(const std::vector<AssetAccessRequest>& requests, CADacomb::GUID& outConflictingGuid) const;
    void acquire(const std::vector<AssetAccessRequest>& requests, const Project& project, std::vector<CADacomb::GUID>& outSharedGuids, std::vector<CADacomb::GUID>& outExclusiveGuids);
    void release(const std::vector<CADacomb::GUID>& sharedGuids, const std::vector<CADacomb::GUID>& exclusiveGuids);

    const std::map<CADacomb::GUID, LockedAssetMetadata>& getExclusiveLockedAssets() const;

  private:
    std::map<CADacomb::GUID, size_t>              sharedReadLockCounts;
    std::map<CADacomb::GUID, LockedAssetMetadata> exclusiveLockedAssets;
};
