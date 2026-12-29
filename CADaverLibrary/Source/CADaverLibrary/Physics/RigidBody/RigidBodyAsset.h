#pragma once

#include "Core/Database/Asset.h"

#include <string>

// SceneGraph node representing a physical rigid body that collects CollisionShape-linked assets in its attached subtree.
class RigidBodyAsset final : public Asset
{
  public:
    RigidBodyAsset();
    explicit RigidBodyAsset(bool isStatic);
    virtual ~RigidBodyAsset();

    std::string getType() const override;
    std::string getDescription() const override;
    size_t      getSizeInBytes() const override;

    bool isStatic() const;
    void setStatic(bool isStatic);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

  private:
    void initializePorts();

    bool staticBody = false;
};
