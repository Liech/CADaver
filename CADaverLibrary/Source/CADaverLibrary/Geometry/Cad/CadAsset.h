#pragma once

#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Asset.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>

namespace CADacomb::CAD
{
    class Shape;
}

// Headless data asset representing CAD model geometry and its tessellated mesh.
class CadAsset : public Asset
{
  public:
    CadAsset();
    virtual ~CadAsset();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;

    const CADacomb::CAD::Shape& getCadShape() const;
    CADacomb::CAD::Shape&       getCadShape();
    void                        setCadShape(std::shared_ptr<CADacomb::CAD::Shape> shape);

    const CADacomb::Triangulation& getTriangulation() const;
    CADacomb::Triangulation&       getTriangulation();
    void                           setTriangulation(std::unique_ptr<CADacomb::Triangulation> tri);
    const std::vector<size_t>&     getTriangleFaceIndices() const;

    const glm::vec3& getMeshColor() const;
    void             setMeshColor(const glm::vec3& color);

    size_t getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    void triangulateShape();

    std::shared_ptr<CADacomb::CAD::Shape>    cadShape;
    std::unique_ptr<CADacomb::Triangulation> triangulation;
    std::vector<size_t>                      triangleFaceIndices;
    glm::vec3                                meshColor = glm::vec3(0.68f, 0.78f, 0.90f);
};
