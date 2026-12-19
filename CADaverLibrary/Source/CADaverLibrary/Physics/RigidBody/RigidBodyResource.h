#pragma once

#include "Core/Database/Asset.h"

#include <string>

// Headless physics resource providing 1:1 rigid body properties via a PhysicsSourcePort.
class RigidBodyResource : public Asset
{
  public:
    RigidBodyResource();
    explicit RigidBodyResource(bool isStatic);
    virtual ~RigidBodyResource();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    size_t                                                   getSizeInBytes() const override;
    bool                                                     hasVisualRepresentation() const override;

    bool isStatic() const;
    void setStatic(bool isStatic);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    bool staticBody = false;
};
