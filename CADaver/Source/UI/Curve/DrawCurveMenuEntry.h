#pragma once

#include "UIElement/Menu/MenuEntry.h"

class ViewportPickingController;

// Menu entry for activating interactive 3D curve drawing in the viewport.
class DrawCurveMenuEntry final : public MenuEntry
{
  public:
    DrawCurveMenuEntry(ViewportPickingController& pickingController, GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows);
    virtual ~DrawCurveMenuEntry();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        click() override;

  private:
    ViewportPickingController& pickingController;
};
