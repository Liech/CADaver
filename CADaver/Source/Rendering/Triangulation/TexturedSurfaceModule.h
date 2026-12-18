#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Rendering/Triangulation/TriangulationSurfaceModule.h"

#include <cstddef>
#include <memory>

namespace Vulcant
{
    class VulcantBuffer;
    class VulcantImage;
}

class TextureResource;
class UVResource;

// Surface module uploading per-face-corner UVs and diffuse Texture from linked UVResource and TextureResource.
class TexturedSurfaceModule : public TriangulationSurfaceModule
{
  public:
    TexturedSurfaceModule();
    virtual ~TexturedSurfaceModule();

    std::string                                            getModuleKey() const override;
    std::vector<uint32_t>                                  getFragmentSpirv() const override;
    bool                                                   isCompatible(const std::string& resourceType) const override;
    void                                                   update(Vulcant::VulcantDevice& device, const TriangulationAsset& asset, const Asset* resource) override;
    std::vector<std::shared_ptr<Vulcant::VulcantResource>> getSet1Resources() const override;

    void setTextureResource(std::shared_ptr<const TextureResource> resource);
    void setUVResource(std::shared_ptr<const UVResource> resource);
    bool consumeResourcesChanged();

  private:
    std::shared_ptr<const TextureResource>  textureResource;
    std::shared_ptr<const UVResource>       uvResource;
    std::unique_ptr<Vulcant::VulcantBuffer> uvBuffer;
    std::unique_ptr<Vulcant::VulcantImage>  textureImage;
    size_t                                  uvCapacity = 0;
    CADacomb::GUID                          lastTextureGuid;
    size_t                                  lastTextureRevision = 0;
    CADacomb::GUID                          lastUvResourceGuid;
    size_t                                  lastUvResourceRevision = 0;
    size_t                                  lastAssetRevision      = 0;
    bool                                    resourcesChanged       = false;
};
