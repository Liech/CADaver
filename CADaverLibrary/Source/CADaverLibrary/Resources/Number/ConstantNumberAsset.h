#pragma once

#include "Core/Database/Asset.h"

#include <string>

// Link-only asset storing a constant scalar number exposed via a NumberSourcePort.
class ConstantNumberAsset : public Asset
{
  public:
    ConstantNumberAsset();
    virtual ~ConstantNumberAsset();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    size_t                                                   getSizeInBytes() const override;
    bool                                                     hasVisualRepresentation() const override;

    double getValue() const;
    void   setValue(double newValue);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    double value = 0.0;
};
