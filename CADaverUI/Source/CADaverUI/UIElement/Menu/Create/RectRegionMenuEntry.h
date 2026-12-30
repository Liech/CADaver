#pragma once

#include "UIElement/Menu/MenuEntry.h"

// Menu entry under Create that creates a new RectRegionAsset and opens the Rect Region Editor.
class RectRegionMenuEntry final : public MenuEntry
{
  public:
    RectRegionMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows);
    virtual ~RectRegionMenuEntry();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        click() override;
};
