#pragma once

#include "Core/Database/Asset.h"
#include "Region/Rect/AABB2.h"

#include <string>

// Headless scene asset representing an orientable 2D rectangular region (local AABB2 + SceneGraph world transform).
class RectRegionAsset final : public Asset
{
  public:
    RectRegionAsset();
    virtual ~RectRegionAsset();

    std::string getType() const override;
    std::string getDescription() const override;
    size_t      getSizeInBytes() const override;

    const AABB2& getBounds() const;
    void         setBounds(const AABB2& newBounds);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

  private:
    AABB2 bounds;
};
