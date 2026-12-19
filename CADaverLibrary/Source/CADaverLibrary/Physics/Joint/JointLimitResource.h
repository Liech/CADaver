#pragma once

#include "CADacomb/Simulation/Physics/Joint/HardLimit.h"
#include "CADacomb/Simulation/Physics/Joint/JointAxis.h"
#include "CADacomb/Simulation/Physics/Joint/SoftLimit.h"
#include "Core/Database/Asset.h"

#include <memory>
#include <string>
#include <vector>

// Headless resource defining per-axis HardLimit, SoftLimit, and friction for a linked JointAsset.
class JointLimitResource : public Asset
{
  public:
    JointLimitResource();
    explicit JointLimitResource(CADacomb::Physics::JointAxis axis);
    virtual ~JointLimitResource();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    size_t                                                   getSizeInBytes() const override;
    bool                                                     hasVisualRepresentation() const override;

    CADacomb::Physics::JointAxis getAxis() const;
    void                         setAxis(CADacomb::Physics::JointAxis axis);

    const CADacomb::Physics::HardLimit& getHardLimit() const;
    void                                setHardLimit(const CADacomb::Physics::HardLimit& hardLimit);

    const CADacomb::Physics::SoftLimit& getSoftLimit() const;
    void                                setSoftLimit(const CADacomb::Physics::SoftLimit& softLimit);

    double getFriction() const;
    void   setFriction(double friction);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    CADacomb::Physics::JointAxis axis = CADacomb::Physics::JointAxis::AngularZ;
    CADacomb::Physics::HardLimit hardLimit;
    CADacomb::Physics::SoftLimit softLimit;
    double                       friction = 0.0;
};
