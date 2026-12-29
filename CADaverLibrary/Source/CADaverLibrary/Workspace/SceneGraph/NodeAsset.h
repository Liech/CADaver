#pragma once

#include "Core/Database/Asset.h"

// Empty spatial transform node providing an Origin and Children BasePort for grouping and anchoring.
class NodeAsset final : public Asset
{
  public:
    NodeAsset();
    virtual ~NodeAsset();

    std::string getType() const override;
    std::string getDescription() const override;
    size_t      getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
};
