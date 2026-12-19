#pragma once

#include "Core/Database/Asset.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

// Headless 3D quad asset in world space that links to a TextureResource via TextureTargetPort.
class TextureAsset : public Asset
{
  public:
    TextureAsset();
    virtual ~TextureAsset();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;

    const glm::dvec2& getWorldSize() const;
    void              setWorldSize(const glm::dvec2& size);

    size_t getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    glm::dvec2 worldSize = glm::dvec2(1.0, 1.0);
};
