#include "UIElement/Menu/File/LoadProjectMenuEntry.h"

#include "Component/LoadFileDialog.h"
#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "Windows/App/Project/TaskNotificationModal.h"
#include "Windows/Windows.h"

LoadProjectMenuEntry::LoadProjectMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("Load Project...", "File/LoadProject", "", gatedDatabase, undoStack, windows)
{
}

LoadProjectMenuEntry::~LoadProjectMenuEntry() {}

std::string LoadProjectMenuEntry::getType() const
{
    return "LoadProject";
}

std::string LoadProjectMenuEntry::getDescription() const
{
    return "Menu: File/LoadProject\nLoads a full project state from a .zip.cadaver archive file.";
}

void LoadProjectMenuEntry::click()
{
    LoadFileDialog dialog;
    dialog.addFilter("CADaver Project", { "cadaver" });
    dialog.execute();

    if (dialog.isCanceled())
    {
        return;
    }

    std::string filePath = dialog.getResultPath();
    if (filePath.empty())
    {
        return;
    }

    Polyglot::Node command = {
        {    "type", "LoadProject" },
        { "version",             1 },
        {  "source",      filePath }
    };
    Polyglot::Node result = gatedDatabase.execute(command);
    if (result["type"].asString() == "LoadProject")
    {
        undoStack.clear();
    }
    else if (result["type"].asString() == "Error")
    {
        windows.open("TaskNotification");
        auto modal = std::dynamic_pointer_cast<TaskNotificationModal>(windows.get("TaskNotification"));
        if (modal)
        {
            modal->setMessage("Operation 'LoadProject' failed: " + result["message"].asString());
        }
    }
}

#ifdef ISTESTPROJECT
#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "Windows/Windows.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("LoadProjectMenuEntry/TypeAndPath")
{
    GatedDatabase        db;
    UndoStack            us(db);
    Windows              windows;
    LoadProjectMenuEntry entry(db, us, windows);

    REQUIRE(entry.getType() == "LoadProject");
    REQUIRE(entry.getLabel() == "Load Project...");
    REQUIRE(entry.getPath() == "File/LoadProject");
    REQUIRE(entry.getShortcut().empty());
    REQUIRE(!entry.getDescription().empty());
}
#endif
