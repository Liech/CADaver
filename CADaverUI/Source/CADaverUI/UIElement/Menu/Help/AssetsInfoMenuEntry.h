#pragma once

#include "UIElement/Menu/MenuEntry.h"

// Menu leaf entry for opening the asset classes viewer.
class AssetsInfoMenuEntry final : public MenuEntry
{
  public:
    AssetsInfoMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows);
    virtual ~AssetsInfoMenuEntry();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        click() override;
};
