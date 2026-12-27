#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Simulation/Physics/SoftBodyMode.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <string>

class SoftBodyResource;

// Command to create a new SoftBodyResource and optionally link it 1:1 to a target geometry asset.
class CreateSoftBodyCommand : public Command
{
  public:
    CreateSoftBodyCommand();
    virtual ~CreateSoftBodyCommand();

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
    void linkToTarget(Database& database) const;

    CADacomb::GUID                    assetGuid;
    std::string                       name;
    CADacomb::Physics::SoftBodyMode   mode               = CADacomb::Physics::SoftBodyMode::Volumetric;
    double                            mass               = 1.0;
    double                            pressure           = 2000.0;
    double                            edgeCompliance     = 0.0001;
    double                            bendCompliance     = 0.001;
    double                            volumeCompliance   = 0.0002;
    int                               internalResolution = 5;
    double                            damping            = 0.25;
    double                            friction           = 0.4;
    double                            restitution        = 0.0;
    int                               solverIterations   = 12;
    CADacomb::GUID                    target;
    std::shared_ptr<SoftBodyResource> createdAsset;
};
