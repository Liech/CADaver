#pragma once

#include "CADacomb/Physics/Joint/JointBreakConfig.h"
#include "Database/Asset.h"

#include <memory>
#include <string>
#include <vector>

// Headless resource defining force and torque break thresholds for a linked JointAsset.
class JointBreakResource : public Asset
{
  public:
    JointBreakResource();
    explicit JointBreakResource(const CADacomb::Physics::JointBreakConfig& breakConfig);
    virtual ~JointBreakResource();

    std::string                                              getType() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    size_t                                                   getSizeInBytes() const override;
    bool                                                     hasVisualRepresentation() const override;

    const CADacomb::Physics::JointBreakConfig& getBreakConfig() const;
    void                                       setBreakConfig(const CADacomb::Physics::JointBreakConfig& breakConfig);

    nlohmann::json toJson(CADacomb::Scene::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore) override;

  private:
    CADacomb::Physics::JointBreakConfig breakConfig;
};
