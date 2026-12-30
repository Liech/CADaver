#pragma once

#include "CADacomb/Geometry/VectorGraphics/Data/VectorGraphics.h"
#include "Core/Database/Asset.h"

#include <memory>
#include <string>

// Headless link-only 2D vector graphics resource placed in 3D space via RectRegionAsset (PlanarSourcePort).
class VectorGraphicsResource final : public Asset
{
  public:
    VectorGraphicsResource();
    virtual ~VectorGraphicsResource();

    std::string getType() const override;
    std::string getDescription() const override;

    const CADacomb::VectorGraphics::VectorGraphics& getVectorGraphics() const;
    CADacomb::VectorGraphics::VectorGraphics&       getVectorGraphics();
    void                                            setVectorGraphics(std::shared_ptr<CADacomb::VectorGraphics::VectorGraphics> document);

    size_t getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

  private:
    std::shared_ptr<CADacomb::VectorGraphics::VectorGraphics> vectorGraphics;
};
