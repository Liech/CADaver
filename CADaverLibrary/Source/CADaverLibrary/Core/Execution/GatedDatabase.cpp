#include "Core/Execution/GatedDatabase.h"

#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Core/Util/RandomScope.h"
#include "CADacomb/Geometry/Volume/MagicaVox/VoxSceneData.h"
#include "CADacomb/Math/Interpolation/ColorTable.h"
#include "CADacomb/Scene/Asset/Asset.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Asset.h"
#include "Core/Database/CadaverAssetFactory.h"
#include "Core/Database/CadaverPorts.h"
#include "Core/Execution/Command.h"
#include "Core/Execution/ErrorResult.h"
#include "Core/Execution/ProjectReadView.h"
#include "Core/Execution/UndoContainer.h"

#include <algorithm>
#include <cassert>
#include <glm/glm.hpp>
#include <iostream>
#include <optional>
#include <set>
#include <stdexcept>
#include <thread>
#include <tuple>

GatedDatabase::GatedDatabase() {}

GatedDatabase::~GatedDatabase()
{
    cancelAllTasks();
    std::unique_lock<std::mutex> lock(tasksMutex);
    workerCv.wait(lock, [this]() { return activeWorkerCount == 0; });
}

std::unique_ptr<ProjectReadView> GatedDatabase::getReadView() const
{
    size_t                                                  topologyRevision  = 0;
    size_t                                                  transformRevision = 0;
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph             = database.getProject().getSceneGraph().lock();
    if (graph)
    {
        topologyRevision  = graph->getTopologyRevision();
        transformRevision = graph->getTransformRevision();
    }
    return std::make_unique<ProjectReadView>(database.getProject(), assetLocks.getExclusiveLockedAssets(), database.getCurrentTime(), stateRevision, topologyRevision, transformRevision);
}

CommandFactory& GatedDatabase::getCommandFactory()
{
    return commandFactory;
}

const CommandFactory& GatedDatabase::getCommandFactory() const
{
    return commandFactory;
}

void GatedDatabase::setUndoCallback(std::function<void(std::unique_ptr<UndoContainer>)> callback)
{
    undoCallback = std::move(callback);
}

void GatedDatabase::setDispatchCallback(std::function<void(std::function<void()>)> callback)
{
    dispatchCallback = std::move(callback);
}

void GatedDatabase::setLogCallback(std::function<void(const std::string&)> callback)
{
    logCallback = std::move(callback);
}

void GatedDatabase::setErrorCallback(std::function<void(const std::string&, const std::string&)> callback)
{
    errorCallback = std::move(callback);
}

void GatedDatabase::setSuccessCallback(std::function<void(const std::string&)> callback)
{
    successCallback = std::move(callback);
}

void GatedDatabase::setOnExecuteCommandCallback(std::function<bool(const Polyglot::Node&)> callback)
{
    onExecuteCommandCallback = std::move(callback);
}

void GatedDatabase::setTaskCallbacks(std::function<void(const CADacomb::GUID&, const std::string&, const std::string&, const std::vector<CADacomb::GUID>&)> onStarted,
                                     std::function<void(const CADacomb::GUID&)>                                                                             onFinished)
{
    taskStartedCallback  = std::move(onStarted);
    taskFinishedCallback = std::move(onFinished);
}

void GatedDatabase::setLocalClientId(const CADacomb::GUID& clientId)
{
    localClientId = clientId;
}

const CADacomb::GUID& GatedDatabase::getLocalClientId() const
{
    return localClientId;
}

bool GatedDatabase::isLocalOriginCommand(const Polyglot::Node& commandNode) const
{
    if (localClientId.isEmpty() || !commandNode.isMap() || !commandNode.contains("originClientId") || !commandNode["originClientId"].isString())
    {
        return true;
    }

    const std::string& originStr = commandNode["originClientId"].asString();
    if (originStr.empty())
    {
        return true;
    }

    return CADacomb::GUID(originStr) == localClientId;
}

Polyglot::Node GatedDatabase::execute(const Polyglot::Node& command)
{
    Polyglot::Node commandNode = command;
    if (recursionLock)
    {
        Polyglot::Node result = ErrorResult("", "Locked", "Only one command can be executed at a time").toNode();
        if (logCallback)
        {
            log("OUT: " + result.toJson().dump(4));
        }
        return result;
    }

    if (onExecuteCommandCallback && !onExecuteCommandCallback(commandNode))
    {
        std::string    rejectedType = commandNode.contains("type") ? commandNode["type"].asString() : "";
        Polyglot::Node result       = ErrorResult(rejectedType, "Rejected", "Command execution rejected").toNode();
        if (logCallback)
        {
            log("OUT: " + result.toJson().dump(4));
        }
        return result;
    }

    std::string commandType;
    if (logCallback)
    {
        log("IN: " + commandNode.toJson().dump(4));
    }
    try
    {
        commandType = static_cast<std::string>(commandNode["type"]);
        (void)static_cast<int>(commandNode["version"]);

        auto cmd = commandFactory.create(commandType);
        if (!cmd)
        {
            Polyglot::Node result = ErrorResult(commandType, "UnknownCommand", "Unknown command type: " + commandType).toNode();
            if (logCallback)
            {
                log("OUT: " + result.toJson().dump(4));
            }
            return result;
        }

        if (commandNode.contains("mergeGuid"))
        {
            cmd->setMergeGuid(CADacomb::GUID(commandNode["mergeGuid"].asString()));
        }
        cmd->setInput(commandNode);

        if (!cmd->isReadOnly())
        {
            assert(!ProjectReadView::isInUse());
        }

        CADacomb::GUID conflictingGuid;
        if (assetLocks.hasConflict(cmd->getRequiredAssets(database), conflictingGuid))
        {
            Polyglot::Node result = ErrorResult(commandType, "AssetLocked", "Asset is currently locked by an active background task: " + conflictingGuid.toString()).toNode();
            if (logCallback)
            {
                log("OUT: " + result.toJson().dump(4));
            }
            return result;
        }

        recursionLock = true;
        std::optional<CADacomb::RandomScope> randomScope;
        if (commandNode.contains("commandSeed"))
        {
            randomScope.emplace(static_cast<uint64_t>(commandNode["commandSeed"].asInt64()));
        }
        Polyglot::Node result = cmd->execute(database);
        randomScope.reset();
        recursionLock = false;

        std::string resultType = result["type"].asString();
        assert(resultType == cmd->getType() || resultType == "Error");

        if (resultType == cmd->getType() && !cmd->isReadOnly())
        {
            stateRevision++;
        }

        if (undoCallback && resultType == cmd->getType() && cmd->isUndoable() && isLocalOriginCommand(commandNode))
        {
            undoCallback(std::make_unique<UndoContainer>(std::move(cmd)));
        }
        if (logCallback)
        {
            log("OUT: " + result.toJson().dump(4));
        }
        return result;
    }
    catch (const std::exception& e)
    {
        recursionLock         = false;
        Polyglot::Node result = ErrorResult(commandType, "Exception", e.what()).toNode();
        if (logCallback)
        {
            log("OUT: " + result.toJson().dump(4));
        }
        return result;
    }
}

void GatedDatabase::undo(UndoContainer& container)
{
    assert(!ProjectReadView::isInUse());
    log("UNDO: " + container.getType());
    if (hasActiveTasks())
    {
        cancelAllTasks();
    }

    recursionLock = true;
    container.undo(database);
    recursionLock = false;
    stateRevision++;
}

void GatedDatabase::redo(UndoContainer& container)
{
    assert(!ProjectReadView::isInUse());
    log("REDO: " + container.getType());
    if (hasActiveTasks())
    {
        cancelAllTasks();
    }

    recursionLock = true;
    container.redo(database);
    recursionLock = false;
    stateRevision++;
}

size_t GatedDatabase::getStateRevision() const
{
    return stateRevision;
}

void GatedDatabase::log(const std::string& msg)
{
    if (logCallback)
    {
        logCallback(msg);
    }
}

bool GatedDatabase::hasActiveTasks() const
{
    std::lock_guard<std::mutex> lock(tasksMutex);
    return !activeTaskGuids.empty();
}

void GatedDatabase::cancelAllTasks()
{
    std::lock_guard<std::mutex> lock(tasksMutex);
    for (const auto& guid : activeTaskGuids)
    {
        CADacomb::ProgressBar::cancel(guid);
    }
}

std::future<Polyglot::Node> GatedDatabase::executeAsync(const Polyglot::Node& command)
{
    Polyglot::Node commandNode = command;
    log("IN: " + commandNode.toJson().dump(4));
    std::string commandType = static_cast<std::string>(commandNode["type"]);
    (void)static_cast<int>(commandNode["version"]);

    auto cmd = commandFactory.create(commandType);
    if (!cmd)
    {
        std::promise<Polyglot::Node> p;
        Polyglot::Node               result = ErrorResult(commandType, "UnknownCommand", "Unknown command type: " + commandType).toNode();
        log("OUT: " + result.toJson().dump(4));
        p.set_value(result);
        return p.get_future();
    }

    if (commandNode.contains("mergeGuid"))
    {
        cmd->setMergeGuid(CADacomb::GUID(commandNode["mergeGuid"].asString()));
    }
    cmd->setInput(commandNode);

    std::vector<AssetAccessRequest> accessRequests = AssetLocks::deduplicateRequests(cmd->getRequiredAssets(database));

    CADacomb::GUID conflictingGuid;
    if (assetLocks.hasConflict(accessRequests, conflictingGuid))
    {
        std::promise<Polyglot::Node> p;
        Polyglot::Node               result = ErrorResult(commandType, "AssetLocked", "Asset is currently locked by an active background task: " + conflictingGuid.toString()).toNode();
        log("OUT: " + result.toJson().dump(4));
        p.set_value(result);
        return p.get_future();
    }

    std::vector<std::shared_ptr<Asset>>                                                                               workerInputAssets;
    std::vector<bool>                                                                                                 workerInputIsSnapshot;
    std::vector<glm::dmat4>                                                                                           workerInputTransforms;
    std::set<CADacomb::GUID>                                                                                          inputAssetIds;
    std::vector<std::tuple<CADacomb::GUID, size_t, CADacomb::GUID, size_t, std::vector<double>, std::vector<double>>> internalLinks;
    std::string                                                                                                       firstAssetName;

    for (const AssetAccessRequest& req : accessRequests)
    {
        std::shared_ptr<Asset> asset = database.getProject().getAsset(req.getAssetGuid());
        if (!asset)
        {
            continue;
        }

        if (firstAssetName.empty())
        {
            firstAssetName = asset->getName();
        }

        glm::dmat4 worldTf = asset->getWorldTransform();
        inputAssetIds.insert(asset->getId());

        if (req.getMode() == AssetAccessMode::SnapshotCopy)
        {
            CadaverAssetFactory::registerAssets();
            CadaverPorts::registerPorts();
            CADacomb::MemoryResourceStore           store;
            nlohmann::json                          serialized = asset->toJson(store);
            std::shared_ptr<CADacomb::Scene::Asset> clonedBase(CADacomb::Scene::AssetFactory::instance().fromJson(serialized, store));
            std::shared_ptr<Asset>                  cloned = std::dynamic_pointer_cast<Asset>(clonedBase);
            if (cloned)
            {
                workerInputAssets.push_back(std::move(cloned));
                workerInputIsSnapshot.push_back(true);
                workerInputTransforms.push_back(worldTf);
                continue;
            }
        }

        workerInputAssets.push_back(asset);
        workerInputIsSnapshot.push_back(false);
        workerInputTransforms.push_back(worldTf);
    }

    if (!inputAssetIds.empty())
    {
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> mainGraph = database.getProject().getSceneGraph().lock();
        for (const std::shared_ptr<CADacomb::SceneGraph::PortConnection>& conn : mainGraph->getConnections())
        {
            if (conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
            {
                continue;
            }
            if (inputAssetIds.count(conn->getParentNodeId()) == 0 || inputAssetIds.count(conn->getChildNodeId()) == 0)
            {
                continue;
            }

            std::shared_ptr<const CADacomb::Scene::Asset> parentNode = mainGraph->getAssets().getAsset(conn->getParentNodeId()).lock();
            std::shared_ptr<const CADacomb::Scene::Asset> childNode  = mainGraph->getAssets().getAsset(conn->getChildNodeId()).lock();
            if (!parentNode || !childNode)
            {
                continue;
            }

            size_t parentPortIndex = parentNode->getPorts().size();
            size_t childPortIndex  = childNode->getPorts().size();
            for (size_t i = 0; i < parentNode->getPorts().size(); i++)
            {
                if (parentNode->getPorts()[i]->getId() == conn->getParentPortId())
                {
                    parentPortIndex = i;
                    break;
                }
            }
            for (size_t i = 0; i < childNode->getPorts().size(); i++)
            {
                if (childNode->getPorts()[i]->getId() == conn->getChildPortId())
                {
                    childPortIndex = i;
                    break;
                }
            }

            if (parentPortIndex < parentNode->getPorts().size() && childPortIndex < childNode->getPorts().size())
            {
                internalLinks.emplace_back(conn->getParentNodeId(), parentPortIndex, conn->getChildNodeId(), childPortIndex, conn->getParentParameters(), conn->getChildParameters());
            }
        }
    }

    std::vector<CADacomb::GUID> sharedLockGuids;
    std::vector<CADacomb::GUID> exclusiveLockGuids;
    assetLocks.acquire(accessRequests, database.getProject(), sharedLockGuids, exclusiveLockGuids);

    CADacomb::GUID taskGuid = CADacomb::GUID::random();
    std::string    taskName = cmd->getType();
    if (!firstAssetName.empty())
    {
        taskName = firstAssetName + " (" + cmd->getType() + ")";
    }

    if (taskStartedCallback)
    {
        std::vector<CADacomb::GUID> taskAssets;
        taskAssets.reserve(inputAssetIds.size());
        for (const CADacomb::GUID& id : inputAssetIds)
        {
            taskAssets.push_back(id);
        }
        taskStartedCallback(taskGuid, cmd->getType(), taskName, taskAssets);
    }

    {
        std::lock_guard<std::mutex> lock(tasksMutex);
        activeTaskGuids.push_back(taskGuid);
        activeWorkerCount++;
    }

    auto                        callerPromise = std::make_shared<std::promise<Polyglot::Node>>();
    std::future<Polyglot::Node> callerFuture  = callerPromise->get_future();

    auto cmdHolder = std::make_shared<std::unique_ptr<Command>>(std::move(cmd));

    double         initialTime    = database.getCurrentTime();
    const bool     hasCommandSeed = commandNode.contains("commandSeed");
    const uint64_t commandSeed    = hasCommandSeed ? static_cast<uint64_t>(commandNode["commandSeed"].asInt64()) : 0ULL;
    const bool     isLocalOrigin  = isLocalOriginCommand(commandNode);

    std::thread worker(
      [this,
       taskGuid,
       workerInputAssets,
       workerInputIsSnapshot,
       workerInputTransforms,
       inputAssetIds,
       internalLinks,
       sharedLockGuids,
       exclusiveLockGuids,
       cmdHolder,
       callerPromise,
       initialTime,
       hasCommandSeed,
       commandSeed,
       isLocalOrigin]()
      {
          CADacomb::ProgressBar::setThreadGuid(taskGuid);

          Database workerDb;
          workerDb.setCurrentTime(initialTime);
          for (size_t i = 0; i < workerInputAssets.size(); i++)
          {
              if (workerInputIsSnapshot[i])
              {
                  workerDb.getProject().addAsset(workerInputAssets[i]);
              }
              else
              {
                  workerDb.getProject().addBorrowedAsset(workerInputAssets[i]);
              }
              workerDb.getProject().setAssetTransformation(workerInputAssets[i]->getId(), workerInputTransforms[i]);
          }
          if (!internalLinks.empty())
          {
              std::shared_ptr<CADacomb::SceneGraph::SceneGraph> workerGraph = workerDb.getProject().getSceneGraph().lock();
              for (const auto& linkData : internalLinks)
              {
                  const CADacomb::GUID&                         parentId   = std::get<0>(linkData);
                  size_t                                        parentIdx  = std::get<1>(linkData);
                  const CADacomb::GUID&                         childId    = std::get<2>(linkData);
                  size_t                                        childIdx   = std::get<3>(linkData);
                  std::shared_ptr<const CADacomb::Scene::Asset> parentNode = workerGraph->getAssets().getAsset(parentId).lock();
                  std::shared_ptr<const CADacomb::Scene::Asset> childNode  = workerGraph->getAssets().getAsset(childId).lock();
                  if (parentNode && childNode && parentIdx < parentNode->getPorts().size() && childIdx < childNode->getPorts().size())
                  {
                      CADacomb::SceneGraph::PortConnection link;
                      link.setMode(CADacomb::SceneGraph::ConnectionMode::Link);
                      link.setParentNodeId(parentId);
                      link.setParentPortId(parentNode->getPorts()[parentIdx]->getId());
                      link.setParentParameters(std::get<4>(linkData));
                      link.setChildNodeId(childId);
                      link.setChildPortId(childNode->getPorts()[childIdx]->getId());
                      link.setChildParameters(std::get<5>(linkData));
                      workerGraph->connect(link);
                  }
              }
          }

          Polyglot::Node executionResult;
          bool           success = false;

          CADacomb::Scene::Asset::setThreadSceneGraphOverride(workerDb.getProject().getSceneGraph());
          std::optional<CADacomb::RandomScope> randomScope;
          if (hasCommandSeed)
          {
              randomScope.emplace(commandSeed);
          }
          try
          {
              executionResult        = (*cmdHolder)->execute(workerDb);
              std::string resultType = executionResult["type"].asString();
              assert(resultType == (*cmdHolder)->getType() || resultType == "Error");
              success = (resultType == (*cmdHolder)->getType());
          }
          catch (const std::exception& e)
          {
              executionResult = ErrorResult((*cmdHolder)->getType(), "Exception", e.what()).toNode();
              success         = false;
          }
          randomScope.reset();
          CADacomb::Scene::Asset::setThreadSceneGraphOverride({});

          if (CADacomb::ProgressBar::isCanceled(taskGuid))
          {
              executionResult = ErrorResult((*cmdHolder)->getType(), "Canceled", "Command execution was canceled").toNode();
              success         = false;
          }

          CADacomb::ProgressBar::setThreadGuid(CADacomb::GUID());

          std::vector<std::shared_ptr<Asset>>                                                                               newAssets;
          std::vector<glm::dmat4>                                                                                           newTransformations;
          std::vector<std::tuple<CADacomb::GUID, size_t, CADacomb::GUID, size_t, std::vector<double>, std::vector<double>>> newLinks;
          std::vector<CADacomb::GUID>                                                                                       removedInputIds;
          if (success)
          {
              std::set<CADacomb::GUID> newAssetIds;
              CADacomb::Scene::Asset::setThreadSceneGraphOverride(workerDb.getProject().getSceneGraph());
              for (const std::shared_ptr<Asset>& asset : workerDb.getProject().getAssets())
              {
                  if (inputAssetIds.count(asset->getId()) == 0)
                  {
                      newAssetIds.insert(asset->getId());
                      newAssets.push_back(asset);
                      newTransformations.push_back(asset->getWorldTransform());
                  }
              }
              CADacomb::Scene::Asset::setThreadSceneGraphOverride({});

              for (const CADacomb::GUID& inputId : inputAssetIds)
              {
                  if (!workerDb.getProject().hasAsset(inputId))
                  {
                      removedInputIds.push_back(inputId);
                  }
              }

              std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> workerGraph = workerDb.getProject().getSceneGraph().lock();
              for (const std::shared_ptr<CADacomb::SceneGraph::PortConnection>& conn : workerGraph->getConnections())
              {
                  if (conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
                  {
                      continue;
                  }
                  if (newAssetIds.count(conn->getParentNodeId()) == 0 && newAssetIds.count(conn->getChildNodeId()) == 0)
                  {
                      continue;
                  }

                  std::shared_ptr<const CADacomb::Scene::Asset> parentNode = workerGraph->getAssets().getAsset(conn->getParentNodeId()).lock();
                  std::shared_ptr<const CADacomb::Scene::Asset> childNode  = workerGraph->getAssets().getAsset(conn->getChildNodeId()).lock();
                  if (!parentNode || !childNode)
                  {
                      continue;
                  }

                  size_t parentPortIndex = parentNode->getPorts().size();
                  size_t childPortIndex  = childNode->getPorts().size();
                  for (size_t i = 0; i < parentNode->getPorts().size(); i++)
                  {
                      if (parentNode->getPorts()[i]->getId() == conn->getParentPortId())
                      {
                          parentPortIndex = i;
                          break;
                      }
                  }
                  for (size_t i = 0; i < childNode->getPorts().size(); i++)
                  {
                      if (childNode->getPorts()[i]->getId() == conn->getChildPortId())
                      {
                          childPortIndex = i;
                          break;
                      }
                  }

                  if (parentPortIndex < parentNode->getPorts().size() && childPortIndex < childNode->getPorts().size())
                  {
                      newLinks.emplace_back(conn->getParentNodeId(), parentPortIndex, conn->getChildNodeId(), childPortIndex, conn->getParentParameters(), conn->getChildParameters());
                  }
              }
          }

          callerPromise->set_value(executionResult);

          auto completion = [this, taskGuid, sharedLockGuids, exclusiveLockGuids, newAssets, newTransformations, newLinks, removedInputIds, cmdHolder, executionResult, success, isLocalOrigin]()
          {
              if (taskFinishedCallback)
              {
                  taskFinishedCallback(taskGuid);
              }
              assetLocks.release(sharedLockGuids, exclusiveLockGuids);

              if (success)
              {
                  std::string operationName = (*cmdHolder)->getType();
                  for (size_t i = 0; i < newAssets.size(); i++)
                  {
                      database.getProject().addAsset(newAssets[i]);
                      database.getProject().setAssetTransformation(newAssets[i]->getId(), newTransformations[i]);
                  }

                  std::shared_ptr<CADacomb::SceneGraph::SceneGraph> mainGraph = database.getProject().getSceneGraph().lock();
                  for (const auto& linkTuple : newLinks)
                  {
                      const CADacomb::GUID& parentId        = std::get<0>(linkTuple);
                      size_t                parentPortIndex = std::get<1>(linkTuple);
                      const CADacomb::GUID& childId         = std::get<2>(linkTuple);
                      size_t                childPortIndex  = std::get<3>(linkTuple);

                      std::shared_ptr<const CADacomb::Scene::Asset> parentNode = mainGraph->getAssets().getAsset(parentId).lock();
                      std::shared_ptr<const CADacomb::Scene::Asset> childNode  = mainGraph->getAssets().getAsset(childId).lock();
                      if (!parentNode || !childNode || parentPortIndex >= parentNode->getPorts().size() || childPortIndex >= childNode->getPorts().size())
                      {
                          continue;
                      }

                      CADacomb::SceneGraph::PortConnection link;
                      link.setMode(CADacomb::SceneGraph::ConnectionMode::Link);
                      link.setParentNodeId(parentId);
                      link.setParentPortId(parentNode->getPorts()[parentPortIndex]->getId());
                      link.setParentParameters(std::get<4>(linkTuple));
                      link.setChildNodeId(childId);
                      link.setChildPortId(childNode->getPorts()[childPortIndex]->getId());
                      link.setChildParameters(std::get<5>(linkTuple));
                      mainGraph->connect(link);
                  }

                  for (const CADacomb::GUID& removedId : removedInputIds)
                  {
                      database.getProject().removeAsset(removedId);
                  }

                  if (undoCallback && *cmdHolder && (*cmdHolder)->isUndoable() && isLocalOrigin)
                  {
                      undoCallback(std::make_unique<UndoContainer>(std::move(*cmdHolder)));
                  }
                  if (successCallback)
                  {
                      successCallback(operationName);
                  }
              }
              else
              {
                  std::string errorType    = executionResult.contains("errorType") ? executionResult["errorType"].asString() : "";
                  std::string errorMessage = executionResult.contains("message") ? executionResult["message"].asString() : "";
                  if (errorCallback && errorType != "Canceled")
                  {
                      if (errorMessage.empty())
                      {
                          errorMessage = errorType.empty() ? "Unknown error" : errorType;
                      }
                      std::string opName = *cmdHolder ? (*cmdHolder)->getType() : "Command";
                      errorCallback(opName, errorMessage);
                  }
              }

              stateRevision++;
              if (logCallback)
              {
                  log("OUT: " + executionResult.toJson().dump(4));
              }

              {
                  std::lock_guard<std::mutex> lock(tasksMutex);
                  auto                        it = std::find(activeTaskGuids.begin(), activeTaskGuids.end(), taskGuid);
                  if (it != activeTaskGuids.end())
                  {
                      activeTaskGuids.erase(it);
                  }
              }
          };

          if (dispatchCallback)
          {
              dispatchCallback(completion);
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

    return callerFuture;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/Volume/MagicaVox/VoxIO.h"
#include "CADacomb/Geometry/Volume/MergeStrategy/MostPrevalentExceptMergeStrategy.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <filesystem>

TEST_CASE("GatedDatabase/LogCallback")
{
    GatedDatabase            gatedDatabase;
    std::vector<std::string> logs;
    gatedDatabase.setLogCallback([&logs](const std::string& msg) { logs.push_back(msg); });

    gatedDatabase.execute({
      {    "type", "ClearProject" },
      { "version",              1 }
    });

    CHECK(logs.size() >= 2);
}

TEST_CASE("GatedDatabase/ExecuteAsyncSaveVoxPreservesLinkedColorTable")
{
    CADacomb::SVO<uint8_t> svo(4u, static_cast<uint8_t>(0), CADacomb::MostPrevalentExceptMergeStrategy<uint8_t, 0>::instance());
    svo.setVoxel(glm::ivec3(0, 0, 0), static_cast<uint8_t>(1));
    svo.setVoxel(glm::ivec3(1, 0, 0), static_cast<uint8_t>(2));
    CADacomb::Interpolation::ColorTable palette(
      { CADacomb::Interpolation::Color(0.0f, 0.0f, 0.0f, 0.0f), CADacomb::Interpolation::Color::fromSRGB(1.0f, 0.0f, 0.0f, 1.0f), CADacomb::Interpolation::Color::fromSRGB(0.0f, 1.0f, 0.0f, 1.0f) });
    std::vector<uint8_t> inputBytes = CADacomb::VoxIO::saveToBytes(svo, palette);
    REQUIRE_FALSE(inputBytes.empty());

    GatedDatabase  gatedDatabase;
    Polyglot::Node loadRes = gatedDatabase.execute({
      {      "type",                         "LoadAsset" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      {      "name",                         "TestColor" },
      { "assetType",                               "Vox" },
      {    "source",                          inputBytes }
    });
    REQUIRE(loadRes["type"].asString() == "LoadAsset");
    std::string voxelGuid = loadRes["assetGuid"].asString();

    std::promise<void> completedPromise;
    std::future<void>  completedFuture = completedPromise.get_future();
    gatedDatabase.setSuccessCallback([&completedPromise](const std::string&) { completedPromise.set_value(); });

    std::filesystem::path tempPath = std::filesystem::temp_directory_path() / "gated_db_vox_palette_test.vox";
    auto                  future   = gatedDatabase.executeAsync({
      {        "type",       "SaveAsset" },
      {     "version",                 1 },
      {   "assetGuid",         voxelGuid },
      { "destination", tempPath.string() }
    });
    Polyglot::Node        result   = future.get();
    completedFuture.get();

    REQUIRE(result["type"].asString() == "SaveAsset");
    REQUIRE(std::filesystem::exists(tempPath));

    CADacomb::VoxSceneData loaded = CADacomb::VoxIO::loadFromFile(tempPath.string());
    std::filesystem::remove(tempPath);

    REQUIRE(loaded.hasSVO());
    REQUIRE(loaded.colorTable.getSize() == 256u);
    CHECK(loaded.colorTable.getColor(1).r == Catch::Approx(1.0f).margin(0.02f));
    CHECK(loaded.colorTable.getColor(1).g == Catch::Approx(0.0f).margin(0.02f));
    CHECK(loaded.colorTable.getColor(2).g == Catch::Approx(1.0f).margin(0.02f));
}

TEST_CASE("GatedDatabase/OnExecuteCommandCallbackCanObserveAndReject")
{
    GatedDatabase gatedDatabase;
    size_t        observedCount = 0;
    gatedDatabase.setOnExecuteCommandCallback(
      [&observedCount](const Polyglot::Node& cmd) -> bool
      {
          observedCount++;
          return !(cmd.contains("type") && cmd["type"].asString() == "GenerateCube");
      });

    Polyglot::Node okRes = gatedDatabase.execute({
      {    "type", "GetAssets" },
      { "version",           1 }
    });
    CHECK(okRes["type"].asString() == "GetAssets");
    CHECK(observedCount == 1u);

    Polyglot::Node rejectedRes = gatedDatabase.execute({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                           "Blocked" }
    });
    CHECK(rejectedRes["type"].asString() == "Error");
    CHECK(rejectedRes["errorType"].asString() == "Rejected");
    CHECK(observedCount == 2u);
    Polyglot::Node assetsRes = gatedDatabase.execute({
      {    "type", "GetAssets" },
      { "version",           1 }
    });
    CHECK(assetsRes["assets"].asArray().empty());
}

TEST_CASE("GatedDatabase/StepTimeIncrementsStateRevision")
{
    GatedDatabase gatedDatabase;
    size_t        revBefore = gatedDatabase.getStateRevision();

    gatedDatabase.execute({
      {    "type", "GetCurrentTime" },
      { "version",                1 }
    });
    CHECK(gatedDatabase.getStateRevision() == revBefore);

    Polyglot::Node stepRes = gatedDatabase.execute({
      {      "type", "StepTime" },
      {   "version",          1 },
      { "deltaTime", 1.0 / 60.0 },
      { "mergeGuid",         "" }
    });
    REQUIRE(stepRes["type"].asString() == "StepTime");
    CHECK(gatedDatabase.getStateRevision() == revBefore + 1u);
}

TEST_CASE("GatedDatabase/GetReadViewExposesProjectAndRevisions")
{
    GatedDatabase gatedDatabase;
    CHECK_FALSE(ProjectReadView::isInUse());

    Polyglot::Node cubeRes = gatedDatabase.execute({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                      "ReadViewCube" }
    });
    REQUIRE(cubeRes["type"].asString() == "GenerateCube");
    CADacomb::GUID cubeId(cubeRes["assetGuid"].asString());

    {
        std::unique_ptr<ProjectReadView> view = gatedDatabase.getReadView();
        REQUIRE(view != nullptr);
        CHECK(ProjectReadView::isInUse());
        CHECK(view->getStateRevision() == gatedDatabase.getStateRevision());
        CHECK(view->getTopologyRevision() > 0u);
        CHECK(view->getTransformRevision() > 0u);
        const Asset* asset = view->tryGetAsset(cubeId);
        REQUIRE(asset != nullptr);
        CHECK(asset->getName() == "ReadViewCube");
        CHECK_FALSE(view->isLockedExclusive(cubeId));

        Polyglot::Node readOnlyRes = gatedDatabase.execute({
          {    "type", "GetAssets" },
          { "version",           1 }
        });
        CHECK(readOnlyRes["type"].asString() == "GetAssets");
    }

    CHECK_FALSE(ProjectReadView::isInUse());
}
#endif
