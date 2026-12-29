#pragma once

#include "UIElement/Menu/MenuEntry.h"

// Menu entry under Create that creates a new CollisionShapeResource and opens the Collision Shape Editor.
class CollisionShapeMenuEntry final : public MenuEntry
{
  public:
    CollisionShapeMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows);
    virtual ~CollisionShapeMenuEntry();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        click() override;
};
