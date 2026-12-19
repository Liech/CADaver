#pragma once

#include "CADacomb/Simulation/Physics/Joint/JointPreset.h"
#include "CADacomb/Simulation/Physics/Joint/JointSwingType.h"
#include "Core/Database/Asset.h"

#include <memory>
#include <string>
#include <vector>

// Spatial asset representing an articulated joint connected via Base ports (Attach or Link) with linkable limit, motor, and break resources.
class JointAsset : public Asset
{
  public:
    JointAsset();
    explicit JointAsset(CADacomb::Physics::JointPreset preset);
    virtual ~JointAsset();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    bool                                                     canConnect(const CADacomb::SceneGraph::PortConnection& connection, const CADacomb::Scene::Asset& otherAsset) const override;
    size_t                                                   getSizeInBytes() const override;

    CADacomb::Physics::JointPreset getPreset() const;
    void                           setPreset(CADacomb::Physics::JointPreset preset);

    CADacomb::Physics::JointSwingType getSwingType() const;
    void                              setSwingType(CADacomb::Physics::JointSwingType swingType);

    bool isEnabled() const;
    void setEnabled(bool enabled);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    CADacomb::Physics::JointPreset    preset    = CADacomb::Physics::JointPreset::Fixed;
    CADacomb::Physics::JointSwingType swingType = CADacomb::Physics::JointSwingType::Pyramid;
    bool                              enabled   = true;
};
