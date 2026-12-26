#include "UIElement/Menu/File/SaveProjectMenuEntry.h"

#include "Component/SaveFileDialog.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/App/Project/TaskNotificationModal.h"
#include "Windows/Windows.h"

SaveProjectMenuEntry::SaveProjectMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("Save Project...", "File/SaveProject", "Ctrl+S", gatedDatabase, undoStack, windows)
{
}

SaveProjectMenuEntry::~SaveProjectMenuEntry() {}

std::string SaveProjectMenuEntry::getType() const
{
    return "SaveProject";
}

std::string SaveProjectMenuEntry::getDescription() const
{
    return "Menu: File/SaveProject\nSaves the full project state to a .zip.cadaver archive file.";
}

void SaveProjectMenuEntry::click()
{
    SaveFileDialog dialog;
    dialog.addFilter("CADaver Project", { "cadaver" });
    dialog.setSaveFileName("project.zip.cadaver");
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

    std::string suffix = ".zip.cadaver";
    if (filePath.size() < suffix.size() || filePath.compare(filePath.size() - suffix.size(), suffix.size(), suffix) != 0)
    {
        std::string shortSuffix = ".cadaver";
        if (filePath.size() >= shortSuffix.size() && filePath.compare(filePath.size() - shortSuffix.size(), shortSuffix.size(), shortSuffix) == 0)
        {
            filePath.erase(filePath.size() - shortSuffix.size());
        }
        filePath += suffix;
    }

    Polyglot::Node command = {
        {        "type", "SaveProject" },
        {     "version",             1 },
        { "destination",      filePath }
    };
    Polyglot::Node result = gatedDatabase.execute(command);
    if (result["type"].asString() == "Error")
    {
        windows.open("TaskNotification");
        auto modal = std::dynamic_pointer_cast<TaskNotificationModal>(windows.get("TaskNotification"));
        if (modal)
        {
            modal->setMessage("Operation 'SaveProject' failed: " + result["message"].asString());
        }
    }
}

#ifdef ISTESTPROJECT
#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "Windows/Windows.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("SaveProjectMenuEntry/TypeAndPath")
{
    GatedDatabase        db;
    UndoStack            us(db);
    Windows              windows;
    SaveProjectMenuEntry entry(db, us, windows);

    REQUIRE(entry.getType() == "SaveProject");
    REQUIRE(entry.getLabel() == "Save Project...");
    REQUIRE(entry.getPath() == "File/SaveProject");
    REQUIRE(entry.getShortcut() == "Ctrl+S");
    REQUIRE(!entry.getDescription().empty());
}
#endif
