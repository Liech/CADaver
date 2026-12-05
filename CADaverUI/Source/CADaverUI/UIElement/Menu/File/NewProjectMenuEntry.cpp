#include "UIElement/Menu/File/NewProjectMenuEntry.h"

#include "Windows/Windows.h"

NewProjectMenuEntry::NewProjectMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("New Project...", "File/NewProject", "", gatedDatabase, undoStack, windows)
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
    windows.open("ClearProject");
}

#ifdef ISTESTPROJECT
#include "Execution/GatedDatabase.h"
#include "Execution/UndoStack.h"
#include "Windows/Windows.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("NewProjectMenuEntry/TypeAndClick")
{
    GatedDatabase       db;
    UndoStack           us(db);
    Windows             windows;
    NewProjectMenuEntry entry(db, us, windows);

    REQUIRE(entry.getType() == "NewProject");
    REQUIRE(entry.getLabel() == "New Project...");
    REQUIRE(entry.getPath() == "File/NewProject");
    REQUIRE(entry.getShortcut().empty());
    REQUIRE(!entry.getDescription().empty());

    entry.click();
    REQUIRE(windows.getOpen().count("ClearProject") == 1);
}
#endif
