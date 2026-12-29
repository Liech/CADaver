#pragma once

#include "UIElement/Menu/MenuEntry.h"

// Menu entry under Create that creates a new BoxRegionAsset and opens the Box Region Editor.
class BoxRegionMenuEntry final : public MenuEntry
{
  public:
    BoxRegionMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows);
    virtual ~BoxRegionMenuEntry();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        click() override;
};
