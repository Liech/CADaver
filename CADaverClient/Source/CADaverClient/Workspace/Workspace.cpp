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
    return preferencesRevision;
}

void Workspace::markPreferencesDirty()
{
    preferencesRevision++;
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

    workspace.getPreferences().getCameraPreferences().setCameraSpeed(2.5f);
    workspace.markPreferencesDirty();
    CHECK(workspace.getSelectionRevision() == 1u);
    CHECK(workspace.getPreferencesRevision() == 1u);
    CHECK(gatedDatabase.getStateRevision() == initialStateRev);
}
#endif
