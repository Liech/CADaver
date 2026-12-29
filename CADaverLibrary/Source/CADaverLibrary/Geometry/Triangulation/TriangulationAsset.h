#pragma once

#include "Core/Database/Asset.h"

#include <memory>
#include <string>

namespace CADacomb
{
    class Triangulation;
}

// Headless data asset containing triangulation geometry and visual properties.
class TriangulationAsset final : public Asset
{
  public:
    TriangulationAsset();
    virtual ~TriangulationAsset();

    std::string getType() const override;
    std::string getDescription() const override;

    const CADacomb::Triangulation& getTriangulation() const;
    CADacomb::Triangulation&       getTriangulation();
    void                           setTriangulation(std::unique_ptr<CADacomb::Triangulation> tri);

    size_t getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

  private:
    void syncPortMetrics();

    std::unique_ptr<CADacomb::Triangulation> triangulation;
};
