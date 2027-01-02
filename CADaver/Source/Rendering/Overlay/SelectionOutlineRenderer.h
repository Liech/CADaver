#pragma once

#include <glm/glm.hpp>
#include <memory>

namespace Vulcant
{
    class VulcantBuffer;
    class VulcantComputeCommand;
    class VulcantDevice;
    class VulcantImage;
    class VulcantSet;
    class VulcantShader;
}

// Manages the offscreen selection mask image and draws screen-space outlines for selected objects.
class SelectionOutlineRenderer final
{
  public:
    SelectionOutlineRenderer(Vulcant::VulcantDevice& device);
    virtual ~SelectionOutlineRenderer();

    void ensureResources(const glm::ivec2& resolution, Vulcant::VulcantImage& colorImage);
    void invalidateSets();
    void clearMask();
    void applyOutline(Vulcant::VulcantImage& colorImage, const glm::vec3& outlineColor);

    Vulcant::VulcantImage& getMaskImage() const;

  private:
    void initializeShaders();
    void rebuildSets(Vulcant::VulcantImage& colorImage);

    Vulcant::VulcantDevice&                         device;
    std::unique_ptr<Vulcant::VulcantImage>          maskImage;
    std::unique_ptr<Vulcant::VulcantBuffer>         outlineParamsUbo;
    std::unique_ptr<Vulcant::VulcantShader>         clearShader;
    std::unique_ptr<Vulcant::VulcantShader>         outlineShader;
    std::unique_ptr<Vulcant::VulcantSet>            clearSet;
    std::unique_ptr<Vulcant::VulcantSet>            outlineSet;
    std::unique_ptr<Vulcant::VulcantComputeCommand> computeCmd;
    const Vulcant::VulcantImage*                    lastColorImage = nullptr;
    glm::ivec2                                      lastResolution = glm::ivec2(0, 0);
};
