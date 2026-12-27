#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Simulation/Physics/Joint/JointBreakConfig.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <string>

class JointBreakResource;

// Creates a JointBreakResource and optionally links it to a target JointAsset.
class CreateJointBreakCommand : public Command
{
  public:
    CreateJointBreakCommand();
    virtual ~CreateJointBreakCommand();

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
    std::string                         name = "JointBreak";
    CADacomb::Physics::JointBreakConfig breakConfig;
    CADacomb::GUID                      target;
    std::shared_ptr<JointBreakResource> createdAsset;
};
