#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Simulation/Physics/Joint/JointAxis.h"
#include "CADacomb/Simulation/Physics/Joint/JointMotor.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <string>

class JointMotorResource;

// Creates a JointMotorResource and optionally links it to a target JointAsset.
class CreateJointMotorCommand : public Command
{
  public:
    CreateJointMotorCommand();
    virtual ~CreateJointMotorCommand();

    std::string    getType() const override;
    int            getVersion() const override;
    std::string    getDescription() const override;
    bool           isReadOnly() const override;
    void           setInput(const Polyglot::Node& input) override;
    Polyglot::Node execute(Database& database) override;

    bool   isUndoable() const override;
    void   undo(Database& database) override;
    void   redo(Database& database) override;
    size_t getUndoSize() const override;

  private:
    CADacomb::GUID                      assetGuid;
    std::string                         name = "JointMotor";
    CADacomb::Physics::JointAxis        axis = CADacomb::Physics::JointAxis::AngularZ;
    CADacomb::Physics::JointMotor       motor;
    CADacomb::GUID                      target;
    std::shared_ptr<JointMotorResource> createdAsset;
};
