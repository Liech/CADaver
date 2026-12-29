#pragma once

#include "UIElement/Menu/MenuEntry.h"

// Menu leaf entry for clearing the current project.
class NewProjectMenuEntry final : public MenuEntry
{
  public:
    NewProjectMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows);
    virtual ~NewProjectMenuEntry();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        click() override;
};
