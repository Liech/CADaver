#pragma once

#include "UIElement/Menu/MenuEntry.h"

// Menu entry under Create that creates a new RigidBodyAsset SceneGraph node and opens the RigidBody Editor.
class RigidBodyMenuEntry final : public MenuEntry
{
  public:
    RigidBodyMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows);
    virtual ~RigidBodyMenuEntry();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        click() override;
};
