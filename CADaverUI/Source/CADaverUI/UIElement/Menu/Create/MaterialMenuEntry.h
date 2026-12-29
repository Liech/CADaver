#pragma once

#include "UIElement/Menu/MenuEntry.h"

// Menu entry under Create that creates a new MaterialResource and opens the Material Editor.
class MaterialMenuEntry final : public MenuEntry
{
  public:
    MaterialMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows);
    virtual ~MaterialMenuEntry();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        click() override;
};
