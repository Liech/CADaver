#pragma once

#include "UIElement/Menu/MenuEntry.h"

// Menu leaf entry for saving the full project state to a .zip.cadaver archive.
class SaveProjectMenuEntry final : public MenuEntry
{
  public:
    SaveProjectMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows);
    virtual ~SaveProjectMenuEntry();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        click() override;
};
