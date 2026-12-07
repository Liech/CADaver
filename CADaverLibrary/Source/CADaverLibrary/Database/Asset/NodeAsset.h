#pragma once

#include "Database/Asset.h"

// Empty spatial transform node providing an Origin and Children MatrixPort for grouping and anchoring.
class NodeAsset : public Asset
{
  public:
    NodeAsset();
    virtual ~NodeAsset();

    std::string getType() const override;
    size_t      getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::Scene::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore) override;
};
