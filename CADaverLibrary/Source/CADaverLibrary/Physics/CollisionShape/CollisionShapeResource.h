#pragma once

#include "Core/Database/Asset.h"

#include <string>

// Headless linkable resource defining per-shape surface physics (friction and restitution) for collision shapes.
class CollisionShapeResource final : public Asset
{
  public:
    CollisionShapeResource();
    virtual ~CollisionShapeResource();

    std::string getType() const override;
    std::string getDescription() const override;
    size_t      getSizeInBytes() const override;

    double getFriction() const;
    void   setFriction(double newFriction);

    double getRestitution() const;
    void   setRestitution(double newRestitution);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

  private:
    double friction    = 0.2;
    double restitution = 0.0;
};
