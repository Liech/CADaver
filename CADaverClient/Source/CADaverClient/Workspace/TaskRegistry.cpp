#include "CADaverClient/Workspace/TaskRegistry.h"

#include "CADacomb/Core/Util/ProgressBar.h"

#include <algorithm>
#include <map>
#include <thread>

TaskRegistry::TaskRegistry() {}

TaskRegistry::~TaskRegistry()
{
    std::vector<CADacomb::GUID> toCancel;
    {
        std::lock_guard<std::mutex> lock(tasksMutex);
        toCancel.reserve(tasks.size());
        for (const ActiveTaskInfo& info : tasks)
        {
            toCancel.push_back(info.taskGuid);
        }
    }

    for (const CADacomb::GUID& taskGuid : toCancel)
    {
        CADacomb::ProgressBar::cancel(taskGuid);
    }

    std::unique_lock<std::mutex> lock(tasksMutex);
    workerCv.wait(lock, [this]() { return activeWorkerCount == 0; });
}

void TaskRegistry::setDispatchCallback(std::function<void(std::function<void()>)> callback)
{
    std::lock_guard<std::mutex> lock(tasksMutex);
    dispatchCallback = std::move(callback);
}

CADacomb::GUID TaskRegistry::runAsync(const std::string& operationName, const std::string& displayName, std::function<void()> work, std::function<void()> onComplete)
{
    CADacomb::GUID                             taskGuid = CADacomb::GUID::random();
    std::function<void(std::function<void()>)> dispatcher;
    {
        std::lock_guard<std::mutex> lock(tasksMutex);
        ActiveTaskInfo              info;
        info.taskGuid      = taskGuid;
        info.operationName = operationName;
        info.displayName   = displayName;
        tasks.push_back(std::move(info));
        dispatcher = dispatchCallback;
        activeWorkerCount++;
    }

    std::thread worker(
      [this, taskGuid, work = std::move(work), onComplete = std::move(onComplete), dispatcher = std::move(dispatcher)]()
      {
          CADacomb::ProgressBar::setThreadGuid(taskGuid);
          if (work)
          {
              work();
          }
          CADacomb::ProgressBar::setThreadGuid(CADacomb::GUID());

          std::function<void()> completion = [this, taskGuid, onComplete]()
          {
              unregisterTask(taskGuid);
              if (onComplete)
              {
                  onComplete();
              }
          };

          if (dispatcher)
          {
              dispatcher(std::move(completion));
          }
          else
          {
              completion();
          }

          {
              std::lock_guard<std::mutex> lock(tasksMutex);
              activeWorkerCount--;
              workerCv.notify_all();
          }
      });
    worker.detach();

    return taskGuid;
}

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

Polyglot::Node TaskRegistry::toAPI() const
{
    std::map<std::string, Polyglot::Node> api;
    api["getActiveTasks"] = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node&) -> Polyglot::Node
      {
          std::vector<Polyglot::Node> taskNodes;
          for (const ActiveTaskInfo& info : getActiveTasks())
          {
              std::vector<Polyglot::Node> assetNodes;
              for (const CADacomb::GUID& assetGuid : info.assetGuids)
              {
                  assetNodes.push_back(Polyglot::Node(assetGuid.toString()));
              }
              std::map<std::string, Polyglot::Node> entry;
              entry["taskGuid"]      = info.taskGuid.toString();
              entry["operationName"] = info.operationName;
              entry["displayName"]   = info.displayName;
              entry["assetGuids"]    = Polyglot::Node(assetNodes);
              taskNodes.push_back(Polyglot::Node(entry));
          }
          return Polyglot::Node(taskNodes);
      });
    api["getProgress"]      = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node& input) -> Polyglot::Node
                                                                                   { return Polyglot::Node(static_cast<double>(getProgress(CADacomb::GUID(input["taskGuid"].asString())))); });
    api["getProgressTiers"] = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node& input) -> Polyglot::Node
      {
          std::vector<Polyglot::Node> tiersArray;
          for (const CADacomb::ProgressBarStatus& tier : getProgressTiers(CADacomb::GUID(input["taskGuid"].asString())))
          {
              std::map<std::string, Polyglot::Node> tierEntry;
              tierEntry["message"] = tier.message;
              tierEntry["current"] = static_cast<int64_t>(tier.current);
              tierEntry["max"]     = static_cast<int64_t>(tier.max);
              tiersArray.push_back(Polyglot::Node(tierEntry));
          }
          return Polyglot::Node(tiersArray);
      });
    api["inspect"] = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node&) -> Polyglot::Node
      {
          std::vector<Polyglot::Node> taskNodes;
          for (const ActiveTaskInfo& info : getActiveTasks())
          {
              std::vector<Polyglot::Node> assetNodes;
              for (const CADacomb::GUID& assetGuid : info.assetGuids)
              {
                  assetNodes.push_back(Polyglot::Node(assetGuid.toString()));
              }
              std::map<std::string, Polyglot::Node> entry;
              entry["taskGuid"]      = info.taskGuid.toString();
              entry["operationName"] = info.operationName;
              entry["displayName"]   = info.displayName;
              entry["assetGuids"]    = Polyglot::Node(assetNodes);
              taskNodes.push_back(Polyglot::Node(entry));
          }
          std::map<std::string, Polyglot::Node> info;
          info["tasks"] = Polyglot::Node(taskNodes);
          return Polyglot::Node(info);
      });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>
#include <future>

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

TEST_CASE("TaskRegistry/RunAsyncExecutesWithProgressAndUnregisters")
{
    TaskRegistry      registry;
    std::promise<int> donePromise;
    std::future<int>  doneFuture = donePromise.get_future();

    int computed = 0;
    registry.runAsync(
      "TestWork",
      "Test Async Work",
      [&computed]()
      {
          CADacomb::ProgressBar bar(2u, "Working");
          bar.addProgress(1u);
          computed = 42;
          bar.addProgress(1u);
      },
      [&donePromise, &computed]() { donePromise.set_value(computed); });

    REQUIRE(doneFuture.get() == 42);
    CHECK(registry.getActiveTasks().empty());
}
#endif
