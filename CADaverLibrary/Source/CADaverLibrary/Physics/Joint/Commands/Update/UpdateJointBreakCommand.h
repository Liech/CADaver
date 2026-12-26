#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Simulation/Physics/Joint/JointBreakConfig.h"
#include "Core/Execution/Command.h"

#include <string>

// Updates force and torque break thresholds of a JointBreakResource.
class UpdateJointBreakCommand : public Command
{
  public:
    UpdateJointBreakCommand();
    virtual ~UpdateJointBreakCommand();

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
    CADacomb::Physics::JointBreakConfig newConfig;
    CADacomb::Physics::JointBreakConfig oldConfig;
    bool                                applied = false;
};
