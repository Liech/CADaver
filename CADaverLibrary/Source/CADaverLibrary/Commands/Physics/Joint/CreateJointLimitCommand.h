#pragma once

#include "CADacomb/Physics/Joint/HardLimit.h"
#include "CADacomb/Physics/Joint/JointAxis.h"
#include "CADacomb/Physics/Joint/SoftLimit.h"
#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

#include <memory>
#include <string>

class JointLimitResource;

// Creates a JointLimitResource and optionally links it to a target JointAsset.
class CreateJointLimitCommand : public Command
{
  public:
    CreateJointLimitCommand();
    virtual ~CreateJointLimitCommand();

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
    std::string                         name = "JointLimit";
    CADacomb::Physics::JointAxis        axis = CADacomb::Physics::JointAxis::AngularZ;
    CADacomb::Physics::HardLimit        hardLimit;
    CADacomb::Physics::SoftLimit        softLimit;
    double                              friction = 0.0;
    CADacomb::GUID                      target;
    std::shared_ptr<JointLimitResource> createdAsset;
};
