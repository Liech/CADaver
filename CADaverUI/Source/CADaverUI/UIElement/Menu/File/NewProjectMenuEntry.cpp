#include "UIElement/Menu/File/NewProjectMenuEntry.h"

#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Windows/Windows.h"

NewProjectMenuEntry::NewProjectMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("New Project", "File/NewProject", "", gatedDatabase, undoStack, windows)
{
}

NewProjectMenuEntry::~NewProjectMenuEntry() {}

std::string NewProjectMenuEntry::getType() const
{
    return "NewProject";
}

std::string NewProjectMenuEntry::getDescription() const
{
    return "Menu: File/NewProject\nClears the current project and starts a new empty project.";
}

void NewProjectMenuEntry::click()
{
    Polyglot::Node command = {
        {    "type", "ClearProject" },
        { "version",              1 }
    };
    windows.enqueue(command);
}

#ifdef ISTESTPROJECT
#include "CADaverClient/CadaverClient.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Windows/Windows.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("NewProjectMenuEntry/TypeAndClick")
{
    CadaverClient client;
    Windows       windows;
    windows.setClient(client);
    windows.setCommandQueue(client.getCommandQueue());
    NewProjectMenuEntry entry(client.getGatedDatabase(), client.getUndoStack(), windows);

    REQUIRE(entry.getType() == "NewProject");
    REQUIRE(entry.getLabel() == "New Project");
    REQUIRE(entry.getPath() == "File/NewProject");
    REQUIRE(entry.getShortcut().empty());
    REQUIRE(!entry.getDescription().empty());

    client.getSequencer().submitAndExecute({
      {      "type",                    "CreateTextNote" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      {      "name",                              "Note" },
      {      "text",                             "Hello" },
      {    "parent",                                  "" }
    });
    REQUIRE(client.getGatedDatabase().getReadView()->getProject().getAssetCount() == 1u);

    entry.click();
    client.getCommandQueue().process(client.getSequencer());
    REQUIRE(windows.getOpen().empty());
    REQUIRE(client.getGatedDatabase().getReadView()->getProject().getAssetCount() == 0u);
}
#endif
