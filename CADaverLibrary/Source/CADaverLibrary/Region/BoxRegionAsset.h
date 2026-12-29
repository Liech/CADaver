#pragma once

#include "CADacomb/Core/Util/AABB3.h"
#include "Core/Database/Asset.h"

#include <string>

// Headless scene asset representing an orientable 3D box region (local AABB3 + SceneGraph world transform).
class BoxRegionAsset final : public Asset
{
  public:
    BoxRegionAsset();
    virtual ~BoxRegionAsset();

    std::string getType() const override;
    std::string getDescription() const override;
    size_t      getSizeInBytes() const override;

    const CADacomb::AABB3& getBounds() const;
    void                   setBounds(const CADacomb::AABB3& newBounds);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

  private:
    CADacomb::AABB3 bounds;
};
