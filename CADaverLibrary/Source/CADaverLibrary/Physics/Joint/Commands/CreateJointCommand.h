#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Simulation/Physics/Joint/JointPreset.h"
#include "CADacomb/Simulation/Physics/Joint/JointSwingType.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <string>

class JointAsset;

// Creates a new JointAsset in the project.
class CreateJointCommand : public Command
{
  public:
    CreateJointCommand();
    virtual ~CreateJointCommand();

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
    void attachToParent(Database& database) const;

    CADacomb::GUID                    assetGuid;
    std::string                       name      = "Joint";
    CADacomb::Physics::JointPreset    preset    = CADacomb::Physics::JointPreset::Fixed;
    CADacomb::Physics::JointSwingType swingType = CADacomb::Physics::JointSwingType::Pyramid;
    CADacomb::GUID                    parent;
    std::shared_ptr<JointAsset>       createdAsset;
};
