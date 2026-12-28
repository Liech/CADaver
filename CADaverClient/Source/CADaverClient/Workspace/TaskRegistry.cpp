#include "CADaverClient/Workspace/TaskRegistry.h"

#include "CADacomb/Core/Util/ProgressBar.h"

#include <algorithm>

TaskRegistry::TaskRegistry() {}

TaskRegistry::~TaskRegistry() {}

void TaskRegistry::registerTask(const CADacomb::GUID& taskGuid, const std::string& operationName, const std::string& displayName, const std::vector<CADacomb::GUID>& assetGuids)
{
    std::lock_guard<std::mutex> lock(tasksMutex);
    ActiveTaskInfo              info;
    info.taskGuid      = taskGuid;
    info.operationName = operationName;
    info.displayName   = displayName;
    info.assetGuids    = assetGuids;
    tasks.push_back(std::move(info));
}

void TaskRegistry::unregisterTask(const CADacomb::GUID& taskGuid)
{
    std::lock_guard<std::mutex> lock(tasksMutex);
    std::erase_if(tasks, [&taskGuid](const ActiveTaskInfo& info) { return info.taskGuid == taskGuid; });
}

std::vector<ActiveTaskInfo> TaskRegistry::getActiveTasks() const
{
    std::lock_guard<std::mutex> lock(tasksMutex);
    return tasks;
}

bool TaskRegistry::findTask(const CADacomb::GUID& taskGuid, ActiveTaskInfo& outTask) const
{
    std::lock_guard<std::mutex> lock(tasksMutex);
    for (const ActiveTaskInfo& info : tasks)
    {
        if (info.taskGuid == taskGuid)
        {
            outTask = info;
            return true;
        }
    }
    return false;
}

bool TaskRegistry::findTaskForAsset(const CADacomb::GUID& assetGuid, ActiveTaskInfo& outTask) const
{
    std::lock_guard<std::mutex> lock(tasksMutex);
    for (const ActiveTaskInfo& info : tasks)
    {
        if (std::find(info.assetGuids.begin(), info.assetGuids.end(), assetGuid) != info.assetGuids.end())
        {
            outTask = info;
            return true;
        }
    }
    return false;
}

float TaskRegistry::getProgress(const CADacomb::GUID& taskGuid) const
{
    std::vector<CADacomb::ProgressBarStatus> tiers = CADacomb::ProgressBar::getProgress(taskGuid);
    if (tiers.empty())
    {
        return 0.0f;
    }

    const CADacomb::ProgressBarStatus& rootTier = tiers.front();
    if (rootTier.max == 0)
    {
        return 0.0f;
    }
    return static_cast<float>(rootTier.current) / static_cast<float>(rootTier.max);
}

std::vector<CADacomb::ProgressBarStatus> TaskRegistry::getProgressTiers(const CADacomb::GUID& taskGuid) const
{
    return CADacomb::ProgressBar::getProgress(taskGuid);
}

void TaskRegistry::cancel(const CADacomb::GUID& taskGuid) const
{
    CADacomb::ProgressBar::cancel(taskGuid);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("TaskRegistry/RegisterFindAndUnregister")
{
    TaskRegistry   registry;
    CADacomb::GUID taskId  = CADacomb::GUID::random();
    CADacomb::GUID assetId = CADacomb::GUID::random();

    CHECK(registry.getActiveTasks().empty());

    registry.registerTask(taskId, "ConvertSvoToStl", "Cube (ConvertSvoToStl)", { assetId });
    REQUIRE(registry.getActiveTasks().size() == 1u);

    ActiveTaskInfo found;
    REQUIRE(registry.findTask(taskId, found));
    CHECK(found.operationName == "ConvertSvoToStl");
    CHECK(found.displayName == "Cube (ConvertSvoToStl)");

    ActiveTaskInfo foundByAsset;
    REQUIRE(registry.findTaskForAsset(assetId, foundByAsset));
    CHECK(foundByAsset.taskGuid == taskId);

    registry.unregisterTask(taskId);
    CHECK(registry.getActiveTasks().empty());
    CHECK_FALSE(registry.findTask(taskId, found));
}
#endif
