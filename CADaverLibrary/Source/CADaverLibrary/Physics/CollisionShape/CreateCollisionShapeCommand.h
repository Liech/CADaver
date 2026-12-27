#pragma once

#include "Core/Execution/Command.h"

#include <memory>
#include <string>

class CollisionShapeResource;

// Command to create a new CollisionShapeResource in the project.
class CreateCollisionShapeCommand : public Command
{
  public:
    CreateCollisionShapeCommand();
    virtual ~CreateCollisionShapeCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    CADacomb::GUID                          assetGuid;
    std::string                             name;
    double                                  friction    = 0.2;
    double                                  restitution = 0.0;
    std::shared_ptr<CollisionShapeResource> createdAsset;
};
