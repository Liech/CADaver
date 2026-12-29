#include "UI/ViewCube/ViewCubeRollClockwiseMenuEntry.h"

#include "Viewport/ViewController.h"

ViewCubeRollClockwiseMenuEntry::ViewCubeRollClockwiseMenuEntry(ViewController& viewController, GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("Roll Clockwise", "Edit/Camera/Roll Clockwise", "", gatedDatabase, undoStack, windows)
  , viewController(viewController)
{
}

ViewCubeRollClockwiseMenuEntry::~ViewCubeRollClockwiseMenuEntry() {}

std::string ViewCubeRollClockwiseMenuEntry::getType() const
{
    return "ViewRollClockwise";
}

std::string ViewCubeRollClockwiseMenuEntry::getDescription() const
{
    return "Menu: Edit/Camera/Roll Clockwise\nRolls viewport camera 90 degrees clockwise around the viewing line.";
}

void ViewCubeRollClockwiseMenuEntry::click()
{
    viewController.rollCw();
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ViewCubeRollClockwiseMenuEntry/Construction")
{
    GatedDatabase                  db;
    UndoStack                      us(db);
    Windows                        windows;
    ViewController                 vc;
    ViewCubeRollClockwiseMenuEntry entry(vc, db, us, windows);

    REQUIRE(entry.getType() == "ViewRollClockwise");
    REQUIRE(entry.getLabel() == "Roll Clockwise");
    REQUIRE(entry.getPath() == "Edit/Camera/Roll Clockwise");
}
#endif
