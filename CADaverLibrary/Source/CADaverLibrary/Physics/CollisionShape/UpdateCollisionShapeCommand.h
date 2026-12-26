#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <string>

// Command to update friction and restitution of an existing CollisionShapeResource.
class UpdateCollisionShapeCommand : public Command
{
  public:
    UpdateCollisionShapeCommand();
    virtual ~UpdateCollisionShapeCommand();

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
    CADacomb::GUID assetGuid;
    double         previousFriction    = 0.2;
    double         newFriction         = 0.2;
    double         previousRestitution = 0.0;
    double         newRestitution      = 0.0;
    bool           executed            = false;
};
