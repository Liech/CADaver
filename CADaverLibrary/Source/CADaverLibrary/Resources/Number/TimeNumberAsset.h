#pragma once

#include "Core/Database/Asset.h"

#include <string>

// Link-only asset exposing the database's current simulation/animation time via a NumberSourcePort.
class TimeNumberAsset : public Asset
{
  public:
    TimeNumberAsset();
    virtual ~TimeNumberAsset();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    size_t                                                   getSizeInBytes() const override;
    bool                                                     hasVisualRepresentation() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
};
