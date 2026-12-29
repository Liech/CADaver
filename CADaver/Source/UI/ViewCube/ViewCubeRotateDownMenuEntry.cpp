#include "UI/ViewCube/ViewCubeRotateDownMenuEntry.h"

#include "Viewport/ViewController.h"

ViewCubeRotateDownMenuEntry::ViewCubeRotateDownMenuEntry(ViewController& viewController, GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("Rotate 90° Down", "Edit/Camera/Rotate Down", "", gatedDatabase, undoStack, windows)
  , viewController(viewController)
{
}

ViewCubeRotateDownMenuEntry::~ViewCubeRotateDownMenuEntry() {}

std::string ViewCubeRotateDownMenuEntry::getType() const
{
    return "ViewRotateDown";
}

std::string ViewCubeRotateDownMenuEntry::getDescription() const
{
    return "Menu: Edit/Camera/Rotate Down\nRotates camera 90 degrees downward around the current target.";
}

void ViewCubeRotateDownMenuEntry::click()
{
    viewController.rotateDown();
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ViewCubeRotateDownMenuEntry/Construction")
{
    GatedDatabase               db;
    UndoStack                   us(db);
    Windows                     windows;
    ViewController              vc;
    ViewCubeRotateDownMenuEntry entry(vc, db, us, windows);

    REQUIRE(entry.getType() == "ViewRotateDown");
    REQUIRE(entry.getLabel() == "Rotate 90° Down");
    REQUIRE(entry.getPath() == "Edit/Camera/Rotate Down");
}
#endif
