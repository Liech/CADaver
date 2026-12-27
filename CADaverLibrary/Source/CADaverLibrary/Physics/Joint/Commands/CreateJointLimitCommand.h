#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Simulation/Physics/Joint/HardLimit.h"
#include "CADacomb/Simulation/Physics/Joint/JointAxis.h"
#include "CADacomb/Simulation/Physics/Joint/SoftLimit.h"
#include "Core/Execution/Command.h"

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
    bool           isReadOnly() const override;
    void           setInput(const Polyglot::Node& input) override;
    Polyglot::Node execute(Database& database) override;

    bool   isUndoable() const override;
    void   undo(Database& database) override;
    void   redo(Database& database) override;
    size_t getUndoSize() const override;

  private:
    CADacomb::GUID                      assetGuid;
    std::string                         name = "JointLimit";
    CADacomb::Physics::JointAxis        axis = CADacomb::Physics::JointAxis::AngularZ;
    CADacomb::Physics::HardLimit        hardLimit;
    CADacomb::Physics::SoftLimit        softLimit;
    double                              friction = 0.0;
    CADacomb::GUID                      target;
    std::shared_ptr<JointLimitResource> createdAsset;
};
