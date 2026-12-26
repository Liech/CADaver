#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Simulation/Physics/SoftBodyMode.h"
#include "Core/Execution/Command.h"

// Command to update properties of an existing SoftBodyResource.
class UpdateSoftBodyCommand : public Command
{
  public:
    UpdateSoftBodyCommand();
    virtual ~UpdateSoftBodyCommand();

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
    CADacomb::GUID                  asset;
    CADacomb::Physics::SoftBodyMode newMode                    = CADacomb::Physics::SoftBodyMode::Volumetric;
    double                          newMass                    = 1.0;
    double                          newPressure                = 2000.0;
    double                          newEdgeCompliance          = 0.0001;
    double                          newBendCompliance          = 0.001;
    double                          newVolumeCompliance        = 0.0002;
    int                             newInternalResolution      = 5;
    double                          newDamping                 = 0.25;
    double                          newFriction                = 0.4;
    double                          newRestitution             = 0.0;
    int                             newSolverIterations        = 12;
    CADacomb::Physics::SoftBodyMode previousMode               = CADacomb::Physics::SoftBodyMode::Volumetric;
    double                          previousMass               = 1.0;
    double                          previousPressure           = 2000.0;
    double                          previousEdgeCompliance     = 0.0001;
    double                          previousBendCompliance     = 0.001;
    double                          previousVolumeCompliance   = 0.0002;
    int                             previousInternalResolution = 5;
    double                          previousDamping            = 0.25;
    double                          previousFriction           = 0.4;
    double                          previousRestitution        = 0.0;
    int                             previousSolverIterations   = 12;
    bool                            executed                   = false;
};
