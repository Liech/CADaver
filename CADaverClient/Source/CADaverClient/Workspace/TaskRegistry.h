#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Core/Util/ProgressBarStatus.h"
#include "CADaverClient/Workspace/ActiveTaskInfo.h"
#include "Polyglot/Node.h"

#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

// Local client registry tracking active background tasks and hosting client-side async work independent of Project.
class TaskRegistry final
{
  public:
    TaskRegistry();
    virtual ~TaskRegistry();

    void setDispatchCallback(std::function<void(std::function<void()>)> callback);

    CADacomb::GUID runAsync(const std::string& operationName, const std::string& displayName, std::function<void()> work, std::function<void()> onComplete = nullptr);

    void registerTask(const CADacomb::GUID& taskGuid, const std::string& operationName, const std::string& displayName, const std::vector<CADacomb::GUID>& assetGuids = {});
    void unregisterTask(const CADacomb::GUID& taskGuid);

    std::vector<ActiveTaskInfo> getActiveTasks() const;
    bool                        findTask(const CADacomb::GUID& taskGuid, ActiveTaskInfo& outTask) const;
    bool                        findTaskForAsset(const CADacomb::GUID& assetGuid, ActiveTaskInfo& outTask) const;

    float                                    getProgress(const CADacomb::GUID& taskGuid) const;
    std::vector<CADacomb::ProgressBarStatus> getProgressTiers(const CADacomb::GUID& taskGuid) const;
    void                                     cancel(const CADacomb::GUID& taskGuid) const;

    Polyglot::Node toAPI() const;

  private:
    mutable std::mutex                         tasksMutex;
    std::condition_variable                    workerCv;
    std::vector<ActiveTaskInfo>                tasks;
    std::function<void(std::function<void()>)> dispatchCallback;
    size_t                                     activeWorkerCount = 0;
};
