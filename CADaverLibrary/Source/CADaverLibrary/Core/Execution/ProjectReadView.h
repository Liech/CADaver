#pragma once

#include "CADacomb/Core/Util/GUID.h"

#include <atomic>
#include <cstddef>
#include <map>
#include <shared_mutex>
#include <vector>

class Asset;
class LockedAssetMetadata;
class Project;

// Scoped read-only view exposing GatedDatabase directly to UI and renderers while enforcing per-asset async write locks.
class ProjectReadView final
{
  public:
    ProjectReadView(const Project&                                       project,
                    const std::map<CADacomb::GUID, LockedAssetMetadata>& lockedAssets,
                    double                                               currentTime,
                    size_t                                               stateRevision,
                    size_t                                               topologyRevision,
                    size_t                                               transformRevision);
    ProjectReadView(const Project&                                       project,
                    const std::map<CADacomb::GUID, LockedAssetMetadata>& lockedAssets,
                    double                                               currentTime,
                    size_t                                               stateRevision,
                    size_t                                               topologyRevision,
                    size_t                                               transformRevision,
                    std::shared_lock<std::shared_mutex>                  readLock,
                    const std::shared_mutex*                             trackedMutex);
    virtual ~ProjectReadView();

    ProjectReadView(const ProjectReadView&)            = delete;
    ProjectReadView& operator=(const ProjectReadView&) = delete;

    const Asset*               tryGetAsset(const CADacomb::GUID& id) const;
    bool                       isLockedExclusive(const CADacomb::GUID& id) const;
    const LockedAssetMetadata* findLockedMetadata(const CADacomb::GUID& id) const;

    const Project& getProject() const;
    double         getCurrentTime() const;
    size_t         getStateRevision() const;
    size_t         getTopologyRevision() const;
    size_t         getTransformRevision() const;

    static bool isInUse();
    static bool isHoldingMutex(const std::shared_mutex& mutex);

  private:
    const Project&                                                   project;
    const std::map<CADacomb::GUID, LockedAssetMetadata>&             lockedAssets;
    double                                                           currentTime       = 0.0;
    size_t                                                           stateRevision     = 0;
    size_t                                                           topologyRevision  = 0;
    size_t                                                           transformRevision = 0;
    std::shared_lock<std::shared_mutex>                              readLock;
    const std::shared_mutex*                                         trackedMutex      = nullptr;
    inline static std::atomic<int>                                   activeReaderCount = 0;
    inline static thread_local std::vector<const std::shared_mutex*> heldMutexes;
};
