#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Database/Database.h"
#include "Core/Execution/AssetLocks.h"
#include "Core/Execution/CommandFactory.h"
#include "Polyglot/Node.h"

#include <condition_variable>
#include <functional>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <nlohmann/json.hpp>
#include <shared_mutex>
#include <string>
#include <vector>

class ProjectReadView;
class UndoContainer;

// Guards access to the Database with a Polyglot::Node-based command boundary.
class GatedDatabase final
{
  public:
    GatedDatabase();
    virtual ~GatedDatabase();

    CommandFactory&       getCommandFactory();
    const CommandFactory& getCommandFactory() const;

    std::unique_ptr<ProjectReadView> getReadView() const;

    void              execute(const Polyglot::Node& command);
    std::future<void> executeAsync(const Polyglot::Node& command);

    void undo(UndoContainer& container);
    void redo(UndoContainer& container);

    size_t getStateRevision() const;

    bool hasActiveTasks() const;
    void cancelAllTasks();

    void setUndoCallback(std::function<void(std::unique_ptr<UndoContainer>)> callback);
    void setDispatchCallback(std::function<void(std::function<void()>)> callback);
    void setLogCallback(std::function<void(const std::string&)> callback);
    void setErrorCallback(std::function<void(const std::string&, const std::string&)> callback);
    void setSuccessCallback(std::function<void(const std::string&)> callback);
    void setOnExecuteCommandCallback(std::function<bool(const Polyglot::Node&)> callback);
    void setTaskCallbacks(std::function<void(const CADacomb::GUID&, const std::string&, const std::string&, const std::vector<CADacomb::GUID>&)> onStarted,
                          std::function<void(const CADacomb::GUID&)>                                                                             onFinished);

    void                  setLocalClientId(const CADacomb::GUID& clientId);
    const CADacomb::GUID& getLocalClientId() const;

  private:
    void log(const std::string& msg);
    bool isLocalOriginCommand(const Polyglot::Node& commandNode) const;

    Database                                                                                                               database;
    CommandFactory                                                                                                         commandFactory;
    AssetLocks                                                                                                             assetLocks;
    std::function<void(std::unique_ptr<UndoContainer>)>                                                                    undoCallback;
    std::function<void(std::function<void()>)>                                                                             dispatchCallback;
    std::function<void(const std::string&)>                                                                                logCallback;
    std::function<void(const std::string&, const std::string&)>                                                            errorCallback;
    std::function<void(const std::string&)>                                                                                successCallback;
    std::function<bool(const Polyglot::Node&)>                                                                             onExecuteCommandCallback;
    std::function<void(const CADacomb::GUID&, const std::string&, const std::string&, const std::vector<CADacomb::GUID>&)> taskStartedCallback;
    std::function<void(const CADacomb::GUID&)>                                                                             taskFinishedCallback;
    mutable std::shared_mutex                                                                                              stateMutex;
    mutable std::mutex                                                                                                     tasksMutex;
    std::condition_variable                                                                                                workerCv;
    std::vector<CADacomb::GUID>                                                                                            activeTaskGuids;
    CADacomb::GUID                                                                                                         localClientId;
    size_t                                                                                                                 activeWorkerCount = 0;
    size_t                                                                                                                 stateRevision     = 0;
    bool                                                                                                                   recursionLock     = false;
};
