#pragma once

#include "CADacomb/Physics/Joint/HardLimit.h"
#include "CADacomb/Physics/Joint/JointAxis.h"
#include "CADacomb/Physics/Joint/SoftLimit.h"
#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

#include <string>

// Updates axis, hard/soft limits, and friction of a JointLimitResource.
class UpdateJointLimitCommand : public Command
{
  public:
    UpdateJointLimitCommand();
    virtual ~UpdateJointLimitCommand();

    std::string    getType() const override;
    int            getVersion() const override;
    std::string    getDescription() const override;
    void           setInput(const Polyglot::Node& input) override;
    nlohmann::json execute(Database& database) override;

    bool   isUndoable() const override;
    void   undo(Database& database) override;
    void   redo(Database& database) override;
    size_t getUndoSize() const override;

  private:
    CADacomb::GUID               assetGuid;
    CADacomb::Physics::JointAxis newAxis = CADacomb::Physics::JointAxis::AngularZ;
    CADacomb::Physics::HardLimit newHard;
    CADacomb::Physics::SoftLimit newSoft;
    double                       newFriction = 0.0;
    CADacomb::Physics::JointAxis oldAxis     = CADacomb::Physics::JointAxis::AngularZ;
    CADacomb::Physics::HardLimit oldHard;
    CADacomb::Physics::SoftLimit oldSoft;
    double                       oldFriction = 0.0;
    bool                         applied     = false;
};
