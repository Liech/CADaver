#include "UI/Curve/DrawCurveMenuEntry.h"

#include "Picking/ViewportPickingController.h"

DrawCurveMenuEntry::DrawCurveMenuEntry(ViewportPickingController& pickingController, GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("Draw Curve", "Create/Draw Curve", "", gatedDatabase, undoStack, windows)
  , pickingController(pickingController)
{
}

DrawCurveMenuEntry::~DrawCurveMenuEntry() {}

std::string DrawCurveMenuEntry::getType() const
{
    return "CreateDrawCurve";
}

std::string DrawCurveMenuEntry::getDescription() const
{
    return "Menu: Create/Draw Curve\nOpens the interactive 3D curve drawing tool (Line, Polyline, Rectangle, Circle, Spline).";
}

void DrawCurveMenuEntry::click()
{
    pickingController.startCurveDraw(CurveKind::Spline);
}
