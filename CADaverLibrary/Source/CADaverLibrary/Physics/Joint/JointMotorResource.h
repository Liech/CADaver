#pragma once

#include "CADacomb/Simulation/Physics/Joint/JointAxis.h"
#include "CADacomb/Simulation/Physics/Joint/JointMotor.h"
#include "Core/Database/Asset.h"

#include <memory>
#include <string>
#include <vector>

// Headless resource defining a per-axis actuator motor for a linked JointAsset.
class JointMotorResource : public Asset
{
  public:
    JointMotorResource();
    explicit JointMotorResource(CADacomb::Physics::JointAxis axis);
    virtual ~JointMotorResource();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    size_t                                                   getSizeInBytes() const override;
    bool                                                     hasVisualRepresentation() const override;

    CADacomb::Physics::JointAxis getAxis() const;
    void                         setAxis(CADacomb::Physics::JointAxis axis);

    const CADacomb::Physics::JointMotor& getMotor() const;
    void                                 setMotor(const CADacomb::Physics::JointMotor& motor);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    CADacomb::Physics::JointAxis  axis = CADacomb::Physics::JointAxis::AngularZ;
    CADacomb::Physics::JointMotor motor;
};
