#pragma once

#include "Snapshot/ProjectSnapshot.h"

#include <cstddef>

class GatedDatabase;

// Frontend cache maintaining a local ProjectSnapshot synchronized with GatedDatabase only when stateRevision changes.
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
    ProjectSnapshot      snapshot;
    const GatedDatabase* lastDatabase   = nullptr;
    size_t               cachedRevision = 0;
    bool                 valid          = false;
};
