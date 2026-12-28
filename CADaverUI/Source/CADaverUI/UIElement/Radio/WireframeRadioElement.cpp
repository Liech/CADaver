#include "UIElement/Radio/WireframeRadioElement.h"

#include "CADaverClient/Workspace/Preferences/RenderPreferences.h"
#include "CADaverClient/Workspace/Workspace.h"
#include "Windows/Windows.h"

WireframeRadioElement::WireframeRadioElement(int targetMode, GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : RadioUIElement("Wireframe", getModeLabel(targetMode), gatedDatabase, undoStack, windows)
  , targetMode(targetMode)
{
}

WireframeRadioElement::~WireframeRadioElement() {}

std::string WireframeRadioElement::getDescription() const
{
    switch (targetMode)
    {
        case 1:
            return "Render option: Wireframe Overlay\nRenders wireframe edges on top of shaded geometry faces.";
        case 2:
            return "Render option: Wireframe Only\nRenders the wireframe edges of meshes without shading.";
        default:
            return "Render option: Wireframe Off\nDisables wireframe rendering to display shaded surfaces only.";
    }
}

void WireframeRadioElement::click()
{
    windows.getWorkspace()->getPreferences().getRenderPreferences().setWireframeMode(targetMode);
}

bool WireframeRadioElement::isSelected() const
{
    return windows.getWorkspace()->getPreferences().getRenderPreferences().getWireframeMode() == targetMode;
}

int WireframeRadioElement::getTargetMode() const
{
    return targetMode;
}

std::string WireframeRadioElement::getModeLabel(int mode)
{
    switch (mode)
    {
        case 1:
            return "Overlay";
        case 2:
            return "Only";
        default:
            return "Off";
    }
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Execution/GatedDatabase.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("WireframeRadioElement/ToggleAndSelection")
{
    GatedDatabase db;
    UndoStack     us(db);
    Workspace     workspace;
    Windows       w;
    w.setWorkspace(workspace);
    WireframeRadioElement offElem(0, db, us, w);
    WireframeRadioElement overlayElem(1, db, us, w);

    REQUIRE(offElem.getTargetMode() == 0);
    REQUIRE(offElem.getLabel() == "Off");
    REQUIRE(offElem.getType() == "Wireframe: Off");
    REQUIRE(offElem.isSelected());
    REQUIRE(!overlayElem.isSelected());

    overlayElem.click();
    REQUIRE(!offElem.isSelected());
    REQUIRE(overlayElem.isSelected());
}
#endif
