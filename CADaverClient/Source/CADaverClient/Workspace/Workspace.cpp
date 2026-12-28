#include "CADaverClient/Workspace/Workspace.h"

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
#endif
