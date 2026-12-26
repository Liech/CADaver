#pragma once

#include "CADaverClient/Snapshot/ProjectSnapshot.h"

#include <cstddef>
#include <cstdint>
#include <memory>

class GatedDatabase;

// Frontend cache maintaining a local ProjectSnapshot synchronized with GatedDatabase only when stateRevision changes,
// plus a lazy central cache for lightweight AssetDetailQuery payloads keyed by asset GUID and effective revision.
class ProjectSnapshotCache
{
  public:
    ProjectSnapshotCache();
    virtual ~ProjectSnapshotCache();

    void                   refresh(GatedDatabase& gatedDatabase);
    void                   invalidate();
    bool                   isValid() const;
    size_t                 getCachedRevision() const;
    const ProjectSnapshot& getSnapshot() const;

  private:
    struct DetailCacheState;

    static uint64_t computeEffectiveRevision(const ProjectSnapshot& snapshot, const AssetSnapshot& asset);
    void            wireDetailProviders();

    ProjectSnapshot                   snapshot;
    std::shared_ptr<DetailCacheState> detailCache;
    const GatedDatabase*              lastDatabase   = nullptr;
    size_t                            cachedRevision = 0;
    bool                              valid          = false;
};
