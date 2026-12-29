#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Rendering/Triangulation/TriangulationSurfaceModule.h"

#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <memory>
#include <vector>

namespace Vulcant
{
    class VulcantBuffer;
}

class FaceValuesResource;

// Surface module evaluating FaceValuesResource via Lua and uploading Set 1 buffers.
class IndexedFaceColorModule final : public TriangulationSurfaceModule
{
  public:
    IndexedFaceColorModule();
    virtual ~IndexedFaceColorModule();

    std::string                                            getModuleKey() const override;
    std::vector<uint32_t>                                  getFragmentSpirv() const override;
    bool                                                   isCompatible(const std::string& resourceType) const override;
    void                                                   update(Vulcant::VulcantDevice& device, const TriangulationAsset& asset, const Asset* resource) override;
    std::vector<std::shared_ptr<Vulcant::VulcantResource>> getSet1Resources() const override;
    std::vector<glm::vec4>                                 evaluatePalette(const FaceValuesResource& faceValues) const;

  private:
    std::unique_ptr<Vulcant::VulcantBuffer> faceValueIndicesBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer> paletteColorsBuffer;
    CADacomb::GUID                          lastResourceGuid;
    size_t                                  lastResourceRevision = 0;
    size_t                                  lastAssetRevision    = 0;
    size_t                                  faceIndexCapacity    = 0;
    size_t                                  paletteCapacity      = 0;
};
