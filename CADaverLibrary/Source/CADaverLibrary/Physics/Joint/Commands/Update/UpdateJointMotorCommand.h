#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Simulation/Physics/Joint/JointAxis.h"
#include "CADacomb/Simulation/Physics/Joint/JointMotor.h"
#include "Core/Execution/Command.h"

#include <string>

// Updates axis and motor parameters of a JointMotorResource.
class UpdateJointMotorCommand : public Command
{
  public:
    UpdateJointMotorCommand();
    virtual ~UpdateJointMotorCommand();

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
    CADacomb::GUID                assetGuid;
    CADacomb::Physics::JointAxis  newAxis = CADacomb::Physics::JointAxis::AngularZ;
    CADacomb::Physics::JointMotor newMotor;
    CADacomb::Physics::JointAxis  oldAxis = CADacomb::Physics::JointAxis::AngularZ;
    CADacomb::Physics::JointMotor oldMotor;
    bool                          applied = false;
};
