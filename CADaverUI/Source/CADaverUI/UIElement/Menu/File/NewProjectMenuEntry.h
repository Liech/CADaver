#pragma once

#include "UIElement/Menu/MenuEntry.h"

// Menu leaf entry for clearing the current project via the ClearProject confirmation modal.
class NewProjectMenuEntry : public MenuEntry
{
  public:
    NewProjectMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows);
    virtual ~NewProjectMenuEntry();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        click() override;
};
