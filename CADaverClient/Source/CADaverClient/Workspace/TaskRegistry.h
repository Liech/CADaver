#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Core/Util/ProgressBarStatus.h"
#include "CADaverClient/Workspace/ActiveTaskInfo.h"

#include <mutex>
#include <string>
#include <vector>

// Local client registry tracking active background tasks independent of the shared Project document.
class TaskRegistry
{
  public:
    TaskRegistry();
    virtual ~TaskRegistry();

    void registerTask(const CADacomb::GUID& taskGuid, const std::string& operationName, const std::string& displayName, const std::vector<CADacomb::GUID>& assetGuids = {});
    void unregisterTask(const CADacomb::GUID& taskGuid);

    std::vector<ActiveTaskInfo> getActiveTasks() const;
    bool                        findTask(const CADacomb::GUID& taskGuid, ActiveTaskInfo& outTask) const;
    bool                        findTaskForAsset(const CADacomb::GUID& assetGuid, ActiveTaskInfo& outTask) const;

    float                                    getProgress(const CADacomb::GUID& taskGuid) const;
    std::vector<CADacomb::ProgressBarStatus> getProgressTiers(const CADacomb::GUID& taskGuid) const;
    void                                     cancel(const CADacomb::GUID& taskGuid) const;

  private:
    mutable std::mutex          tasksMutex;
    std::vector<ActiveTaskInfo> tasks;
};
