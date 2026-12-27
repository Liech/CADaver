#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <string>

class RigidBodyAsset;

// Command to create a new RigidBodyAsset SceneGraph node in the project.
class CreateRigidBodyCommand : public Command
{
  public:
    CreateRigidBodyCommand();
    virtual ~CreateRigidBodyCommand();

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
    CADacomb::GUID                  assetGuid;
    std::string                     name;
    bool                            isStatic = false;
    std::shared_ptr<RigidBodyAsset> createdAsset;
};
