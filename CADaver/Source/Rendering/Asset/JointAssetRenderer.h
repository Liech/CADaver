#pragma once

#include "CADacomb/Simulation/Physics/Joint/HardLimit.h"
#include "CADacomb/Simulation/Physics/Joint/JointMotor.h"
#include "CADacomb/Simulation/Physics/Joint/SoftLimit.h"
#include "Rendering/AssetOutlineParams.h"
#include "Rendering/AssetRenderer.h"
#include "Vulcant/Toolkit/Renderer/MeshRenderer.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <array>
#include <glm/glm.hpp>
#include <limits>
#include <memory>
#include <string>
#include <vector>

namespace Vulcant
{
    class VulcantBuffer;
    class VulcantGraphicCommand;
    class VulcantGraphicPipeline;
    class VulcantSet;
    class VulcantShader;
}

class JointAsset;
class Renderer;

// Renders a centered 3D wireframe glyph for a JointAsset that conveys preset, swing type, limits, motors, breakable, and enabled state.
class JointAssetRenderer : public AssetRenderer
{
  public:
    JointAssetRenderer();
    virtual ~JointAssetRenderer();

    void setAsset(const CADacomb::GUID& assetId) override;
    void render(Renderer& renderer, GatedDatabase& gatedDatabase, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    void        initializeResources(Renderer& renderer);
    void        ensurePipeline(Renderer& renderer);
    void        invalidatePipeline();
    void        resolveJointState(const ProjectSnapshot& projectSnapshot, const JointAsset& jointAsset);
    std::string buildStateSignature(const JointAsset& jointAsset) const;
    void        rebuildGeometry(const JointAsset& jointAsset);
    void        appendOutlineQuad(const glm::vec3& p0, const glm::vec3& p1);
    void        appendArc(const glm::vec3& axisA, const glm::vec3& axisB, float radius, float startAngle, float endAngle, int segments);
    void        appendCircle(const glm::vec3& axisA, const glm::vec3& axisB, float radius, int segments);
    void        appendBox(float halfExtent);
    void        appendOctahedron(float radius);
    void        appendLinearAxis(int axisIndex, const glm::vec3& dir, const glm::vec3& perpA, const glm::vec3& perpB);
    void        appendAngularAxis(int axisIndex, const glm::vec3& rotAxis, const glm::vec3& planeA, const glm::vec3& planeB);
    void        appendSwingLimitEnvelope(const JointAsset& jointAsset);

    CADacomb::GUID                                   assetId;
    glm::dmat4                                       uploadedWorldTransform = glm::dmat4(1.0);
    bool                                             uploadedEnabled        = true;
    size_t                                           lastStateRevision      = std::numeric_limits<size_t>::max();
    std::unique_ptr<Vulcant::VulcantShader>          outlineVertShader;
    std::unique_ptr<Vulcant::VulcantShader>          outlineFragShader;
    std::unique_ptr<Vulcant::VulcantGraphicPipeline> outlinePipeline;
    std::unique_ptr<Vulcant::VulcantSet>             outlineDescriptorSet;
    std::unique_ptr<Vulcant::VulcantBuffer>          sceneDataUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          outlineParamsUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          vertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          indirectBuffer;
    std::unique_ptr<Vulcant::VulcantGraphicCommand>  drawCmd;
    std::vector<Vulcant::Toolkit::MeshVertex>        cachedVertices;
    std::array<CADacomb::Physics::HardLimit, 6>      hardLimits;
    std::array<CADacomb::Physics::SoftLimit, 6>      softLimits;
    std::array<CADacomb::Physics::JointMotor, 6>     motors;
    bool                                             breakable = false;
    std::string                                      lastSignature;
    glm::ivec2                                       lastResolution = glm::ivec2(0, 0);
    uint32_t                                         vertexCount    = 0;
    bool                                             dirty          = true;
};
