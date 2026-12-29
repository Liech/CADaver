#pragma once

#include "UIElement/Menu/MenuEntry.h"

// Menu leaf entry for loading a full project state from a .zip.cadaver archive.
class LoadProjectMenuEntry final : public MenuEntry
{
  public:
    LoadProjectMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows);
    virtual ~LoadProjectMenuEntry();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        click() override;
};
