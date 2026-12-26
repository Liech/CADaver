#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Simulation/Physics/Joint/JointPreset.h"
#include "CADacomb/Simulation/Physics/Joint/JointSwingType.h"
#include "Core/Execution/Command.h"

#include <string>

// Updates preset, swingType, and enabled state of a JointAsset.
class UpdateJointCommand : public Command
{
  public:
    UpdateJointCommand();
    virtual ~UpdateJointCommand();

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
    CADacomb::GUID                    assetGuid;
    CADacomb::Physics::JointPreset    newPreset    = CADacomb::Physics::JointPreset::Fixed;
    CADacomb::Physics::JointSwingType newSwingType = CADacomb::Physics::JointSwingType::Pyramid;
    bool                              newEnabled   = true;
    CADacomb::Physics::JointPreset    oldPreset    = CADacomb::Physics::JointPreset::Fixed;
    CADacomb::Physics::JointSwingType oldSwingType = CADacomb::Physics::JointSwingType::Pyramid;
    bool                              oldEnabled   = true;
    bool                              applied      = false;
};
