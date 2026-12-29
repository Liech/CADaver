#include "UI/ViewCube/ViewCubeToggleOrthographicMenuEntry.h"

#include "Viewport/ViewController.h"

ViewCubeToggleOrthographicMenuEntry::ViewCubeToggleOrthographicMenuEntry(ViewController& viewController, GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("Toggle Orthographic", "Edit/Camera/Toggle Orthographic", "", gatedDatabase, undoStack, windows)
  , viewController(viewController)
{
}

ViewCubeToggleOrthographicMenuEntry::~ViewCubeToggleOrthographicMenuEntry() {}

std::string ViewCubeToggleOrthographicMenuEntry::getType() const
{
    return "ViewToggleOrthographic";
}

std::string ViewCubeToggleOrthographicMenuEntry::getDescription() const
{
    return "Menu: Edit/Camera/Toggle Orthographic\nToggles viewport camera between perspective and orthographic projection mode.";
}

void ViewCubeToggleOrthographicMenuEntry::click()
{
    viewController.toggleProjection();
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ViewCubeToggleOrthographicMenuEntry/Construction")
{
    GatedDatabase                       db;
    UndoStack                           us(db);
    Windows                             windows;
    ViewController                      vc;
    ViewCubeToggleOrthographicMenuEntry entry(vc, db, us, windows);

    REQUIRE(entry.getType() == "ViewToggleOrthographic");
    REQUIRE(entry.getLabel() == "Toggle Orthographic");
    REQUIRE(entry.getPath() == "Edit/Camera/Toggle Orthographic");
}
#endif
