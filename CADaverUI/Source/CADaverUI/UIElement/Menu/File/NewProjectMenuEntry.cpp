#include "UIElement/Menu/File/NewProjectMenuEntry.h"

#include "Core/Execution/GatedDatabase.h"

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
    gatedDatabase.execute(command);
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("NewProjectMenuEntry/TypeAndClick")
{
    GatedDatabase       db;
    UndoStack           us(db);
    Windows             windows;
    NewProjectMenuEntry entry(db, us, windows);

    REQUIRE(entry.getType() == "NewProject");
    REQUIRE(entry.getLabel() == "New Project");
    REQUIRE(entry.getPath() == "File/NewProject");
    REQUIRE(entry.getShortcut().empty());
    REQUIRE(!entry.getDescription().empty());

    db.execute({
      {      "type",                    "CreateTextNote" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      {      "name",                              "Note" },
      {      "text",                             "Hello" },
      {    "parent",                                  "" }
    });
    REQUIRE(db.execute({
              {    "type", "GetAssetCount" },
              { "version",               1 }
    })["count"]
              .asInt() == 1);

    entry.click();
    REQUIRE(windows.getOpen().empty());
    REQUIRE(db.execute({
              {    "type", "GetAssetCount" },
              { "version",               1 }
    })["count"]
              .asInt() == 0);
}
#endif
