#pragma once

#include "Core/Database/Asset.h"

#include <memory>
#include <string>

namespace CADacomb
{
    class Triangulation;
}

namespace CADacomb::CAD
{
    class Shape;
}

// Headless data asset representing CAD model geometry and its tessellated mesh.
class CadAsset final : public Asset
{
  public:
    CadAsset();
    virtual ~CadAsset();

    std::string getType() const override;
    std::string getDescription() const override;

    const CADacomb::CAD::Shape& getCadShape() const;
    CADacomb::CAD::Shape&       getCadShape();
    void                        setCadShape(std::shared_ptr<CADacomb::CAD::Shape> shape);

    const CADacomb::Triangulation& getTriangulation() const;
    CADacomb::Triangulation&       getTriangulation();
    void                           setTriangulation(std::unique_ptr<CADacomb::Triangulation> tri);
    const std::vector<size_t>&     getTriangleFaceIndices() const;

    size_t getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

  private:
    void triangulateShape();

    std::shared_ptr<CADacomb::CAD::Shape>    cadShape;
    std::unique_ptr<CADacomb::Triangulation> triangulation;
    std::vector<size_t>                      triangleFaceIndices;
};
