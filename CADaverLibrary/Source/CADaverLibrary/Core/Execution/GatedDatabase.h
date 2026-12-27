#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Database/Database.h"
#include "Core/Execution/CommandFactory.h"
#include "Core/Execution/LockedAssetMetadata.h"
#include "Polyglot/Node.h"

#include <condition_variable>
#include <functional>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

class BulkViewRAII;
class ProjectReadView;
class SelectionViewRAII;
class UndoContainer;

// Guards access to the Database with a Polyglot::Node-based command boundary.
class GatedDatabase
{
  public:
    GatedDatabase();
    virtual ~GatedDatabase();

    CommandFactory&       getCommandFactory();
    const CommandFactory& getCommandFactory() const;

    virtual std::unique_ptr<BulkViewRAII>      getBulkView(const CADacomb::GUID& assetGuid) const;
    virtual std::unique_ptr<SelectionViewRAII> getSelectionView(const CADacomb::GUID& assetGuid) const;
    std::unique_ptr<ProjectReadView>           getReadView() const;
    const Selection&                           getSelection() const;
    const Preferences&                         getPreferences() const;

    Polyglot::Node              execute(const Polyglot::Node& command);
    std::future<Polyglot::Node> executeAsync(const Polyglot::Node& command);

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

  private:
    void log(const std::string& msg);

    Database                                                    database;
    CommandFactory                                              commandFactory;
    std::function<void(std::unique_ptr<UndoContainer>)>         undoCallback;
    std::function<void(std::function<void()>)>                  dispatchCallback;
    std::function<void(const std::string&)>                     logCallback;
    std::function<void(const std::string&, const std::string&)> errorCallback;
    std::function<void(const std::string&)>                     successCallback;
    std::function<bool(const Polyglot::Node&)>                  onExecuteCommandCallback;
    mutable std::mutex                                          tasksMutex;
    std::condition_variable                                     workerCv;
    std::vector<CADacomb::GUID>                                 activeTaskGuids;
    std::map<CADacomb::GUID, LockedAssetMetadata>               exclusiveLockedAssets;
    size_t                                                      activeWorkerCount = 0;
    size_t                                                      stateRevision     = 0;
    bool                                                        recursionLock     = false;
};
