#include "UIElement/Menu/File/LoadProjectMenuEntry.h"

#include "CADaverClient/Execution/CommandSequencer.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "CADaverClient/FileReader.h"
#include "CADaverClient/Workspace/TaskRegistry.h"
#include "CADaverClient/Workspace/Workspace.h"
#include "Component/LoadFileDialog.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/App/TaskNotificationModal.h"
#include "Windows/Windows.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <vector>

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

    Workspace* ws = windows.getWorkspace();
    if (!ws)
    {
        return;
    }

    std::string                           fileName    = std::filesystem::path(filePath).filename().string();
    UndoStack*                            undo        = &undoStack;
    Windows*                              win         = &windows;
    std::shared_ptr<std::vector<uint8_t>> loadedBytes = std::make_shared<std::vector<uint8_t>>();

    ws->getTaskRegistry().runAsync(
      "ReadFile",
      "Reading " + fileName,
      [filePath, loadedBytes]() { *loadedBytes = FileReader::readBytes(filePath); },
      [undo, win, loadedBytes]()
      {
          if (loadedBytes->empty())
          {
              return;
          }
          Polyglot::Node command = {
              {    "type", "LoadProject" },
              { "version",             1 },
              {  "source",  *loadedBytes }
          };
          try
          {
              if (CommandSequencer* sequencer = win->getSequencer())
              {
                  sequencer->submitAndExecute(command);
              }
              undo->clear();
          }
          catch (const std::exception& e)
          {
              win->open("TaskNotification");
              auto modal = std::dynamic_pointer_cast<TaskNotificationModal>(win->get("TaskNotification"));
              if (modal)
              {
                  modal->setMessage(std::string("Operation 'LoadProject' failed: ") + e.what());
              }
          }
      });
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/CommandSequencer.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Execution/GatedDatabase.h"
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
