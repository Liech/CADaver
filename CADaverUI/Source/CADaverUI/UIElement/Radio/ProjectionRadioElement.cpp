#include "UIElement/Radio/ProjectionRadioElement.h"

#include "CADaverClient/Workspace/Preferences/CameraPreferences.h"
#include "CADaverClient/Workspace/Workspace.h"
#include "Windows/Windows.h"

ProjectionRadioElement::ProjectionRadioElement(bool orthographic, GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : RadioUIElement("Projection", getProjectionLabel(orthographic), gatedDatabase, undoStack, windows)
  , orthographic(orthographic)
{
}

ProjectionRadioElement::~ProjectionRadioElement() {}

std::string ProjectionRadioElement::getDescription() const
{
    if (orthographic)
    {
        return "Camera projection option: Orthogonal\nRenders geometry with parallel projection and uniform scale (orthogonally).";
    }
    return "Camera projection option: Perspective\nRenders geometry with perspective depth and foreshortening.";
}

void ProjectionRadioElement::click()
{
    windows.getWorkspace()->getPreferences().getCameraPreferences().setOrthographic(orthographic);
}

bool ProjectionRadioElement::isSelected() const
{
    return windows.getWorkspace()->getPreferences().getCameraPreferences().isOrthographic() == orthographic;
}

bool ProjectionRadioElement::isOrthographic() const
{
    return orthographic;
}

std::string ProjectionRadioElement::getProjectionLabel(bool orthographic)
{
    if (orthographic)
    {
        return "Orthogonal";
    }
    return "Perspective";
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Execution/GatedDatabase.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ProjectionRadioElement/ToggleAndSelection")
{
    GatedDatabase db;
    UndoStack     us(db);
    Workspace     workspace;
    Windows       w;
    w.setWorkspace(workspace);
    ProjectionRadioElement perspElem(false, db, us, w);
    ProjectionRadioElement orthoElem(true, db, us, w);

    REQUIRE(!perspElem.isOrthographic());
    REQUIRE(perspElem.getLabel() == "Perspective");
    REQUIRE(perspElem.getType() == "Projection: Perspective");
    REQUIRE(perspElem.isSelected());
    REQUIRE(!orthoElem.isSelected());

    orthoElem.click();
    REQUIRE(!perspElem.isSelected());
    REQUIRE(orthoElem.isSelected());
}
#endif
