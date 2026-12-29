#include "CADaverClient/Workspace/Workspace.h"

#include <functional>
#include <map>

Workspace::Workspace() {}

Workspace::~Workspace() {}

Selection& Workspace::getSelection()
{
    return selection;
}

const Selection& Workspace::getSelection() const
{
    return selection;
}

size_t Workspace::getSelectionRevision() const
{
    return selection.getRevision();
}

Preferences& Workspace::getPreferences()
{
    return preferences;
}

const Preferences& Workspace::getPreferences() const
{
    return preferences;
}

size_t Workspace::getPreferencesRevision() const
{
    return preferences.getRevision();
}

TaskRegistry& Workspace::getTaskRegistry()
{
    return taskRegistry;
}

const TaskRegistry& Workspace::getTaskRegistry() const
{
    return taskRegistry;
}

Polyglot::Node Workspace::toAPI() const
{
    std::map<std::string, Polyglot::Node> api;
    api["getPreferences"]  = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return preferences.toAPI(); });
    api["getSelection"]    = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return selection.toAPI(); });
    api["getTaskRegistry"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return taskRegistry.toAPI(); });
    api["inspect"]         = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node&) -> Polyglot::Node
      {
          std::map<std::string, Polyglot::Node> info;
          info["preferences"]  = preferences.toAPI()["inspect"].asFunction()(Polyglot::Node());
          info["selection"]    = selection.toAPI()["inspect"].asFunction()(Polyglot::Node());
          info["taskRegistry"] = taskRegistry.toAPI()["inspect"].asFunction()(Polyglot::Node());
          return Polyglot::Node(info);
      });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/GatedDatabase.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Workspace/TracksSelectionAndPreferencesRevisionsIndependently")
{
    Workspace     workspace;
    GatedDatabase gatedDatabase;

    size_t initialStateRev = gatedDatabase.getStateRevision();
    CHECK(workspace.getSelectionRevision() == 0u);
    CHECK(workspace.getPreferencesRevision() == 0u);

    SelectionEntry entry;
    entry.setTargetGuid(CADacomb::GUID::random());
    workspace.getSelection().select(entry);
    CHECK(workspace.getSelectionRevision() == 1u);
    CHECK(workspace.getPreferencesRevision() == 0u);
    CHECK(gatedDatabase.getStateRevision() == initialStateRev);

    int callbackCount = 0;
    workspace.getPreferences().getCameraPreferences().setOnChanged([&callbackCount]() { callbackCount++; });
    workspace.getPreferences().getCameraPreferences().setCameraSpeed(2.5f);
    CHECK(workspace.getSelectionRevision() == 1u);
    CHECK(workspace.getPreferencesRevision() == 1u);
    CHECK(callbackCount == 1);
    CHECK(gatedDatabase.getStateRevision() == initialStateRev);
}

TEST_CASE("Workspace/ToAPIExposesPreferencesSelectionAndTasks")
{
    Workspace            workspace;
    SelectionEntry       entry;
    const CADacomb::GUID assetGuid = CADacomb::GUID::random();
    entry.setTargetGuid(assetGuid);
    workspace.getSelection().select(entry);
    workspace.getPreferences().getCameraPreferences().setCameraSpeed(3.0f);

    const CADacomb::GUID taskGuid = CADacomb::GUID::random();
    workspace.getTaskRegistry().registerTask(taskGuid, "Op", "Display", { assetGuid });

    Polyglot::Node api = workspace.toAPI();
    CHECK(api["getPreferences"].asFunction()(Polyglot::Node())["getRevision"].asFunction()(Polyglot::Node()).asInt64() == 1);
    Polyglot::Node selApi = api["getSelection"].asFunction()(Polyglot::Node());
    CHECK(selApi["isSelected"]
            .asFunction()(Polyglot::Node({
              { "assetGuid", assetGuid.toString() }
    }))
            .asBool());
    Polyglot::Node tasksApi = api["getTaskRegistry"].asFunction()(Polyglot::Node());
    CHECK(tasksApi["getActiveTasks"].asFunction()(Polyglot::Node()).asArray().size() == 1u);
    Polyglot::Node inspected = api["inspect"].asFunction()(Polyglot::Node());
    CHECK(inspected.contains("preferences"));
    CHECK(inspected.contains("selection"));
    CHECK(inspected.contains("taskRegistry"));

    workspace.getPreferences().getCameraPreferences().setCameraSpeed(5.0f);
    CHECK(api["getPreferences"].asFunction()(Polyglot::Node())["getRevision"].asFunction()(Polyglot::Node()).asInt64() == 2);
    workspace.getSelection().clear();
    CHECK(selApi["getEntries"].asFunction()(Polyglot::Node()).asArray().empty());
    workspace.getTaskRegistry().unregisterTask(taskGuid);
    CHECK(tasksApi["getActiveTasks"].asFunction()(Polyglot::Node()).asArray().empty());
}
#endif
