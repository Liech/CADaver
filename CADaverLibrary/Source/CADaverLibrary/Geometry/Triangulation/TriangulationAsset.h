#pragma once

#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Asset.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>

// Headless data asset containing triangulation geometry and visual properties.
class TriangulationAsset : public Asset
{
  public:
    TriangulationAsset();
    virtual ~TriangulationAsset();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;

    const CADacomb::Triangulation& getTriangulation() const;
    CADacomb::Triangulation&       getTriangulation();
    void                           setTriangulation(std::unique_ptr<CADacomb::Triangulation> tri);

    const glm::vec3& getMeshColor() const;
    void             setMeshColor(const glm::vec3& color);

    size_t getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    std::unique_ptr<CADacomb::Triangulation> triangulation;
    glm::vec3                                meshColor = glm::vec3(0.75f, 0.78f, 0.82f);
};
