#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <string>

class RigidBodyResource;

// Command to create a new RigidBodyResource and optionally link it 1:1 to a target geometry asset.
class CreateRigidBodyCommand : public Command
{
  public:
    CreateRigidBodyCommand();
    virtual ~CreateRigidBodyCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    void linkToTarget(Database& database) const;

    std::string                        name;
    bool                               isStatic = false;
    CADacomb::GUID                     target;
    std::shared_ptr<RigidBodyResource> createdAsset;
};
