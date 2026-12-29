#pragma once

#include "Vulcant/Toolkit/SceneData.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <memory>

namespace Vulcant
{
    class VulcantBuffer;
    class VulcantDevice;
    class VulcantGraphicCommand;
    class VulcantGraphicPipeline;
    class VulcantImage;
    class VulcantSet;
    class VulcantShader;
}

// FPS-driven adaptive SDF quality controller with shared low-resolution offscreen targets and depth-aware upscaling.
class AdaptiveSdfTarget final
{
  public:
    explicit AdaptiveSdfTarget(Vulcant::VulcantDevice& device);
    virtual ~AdaptiveSdfTarget();

    void beginFrame(const Vulcant::Toolkit::SceneData& sceneData, size_t stateRevision, const glm::ivec2& viewportResolution);
    void invalidatePipelines();

    bool  isLowResActive() const;
    float getResolutionScale() const;
    float getStepScaleFactor() const;
    float getEpsilonFactor() const;

    void markSdfRendered();
    void prepareLowResPass();

    Vulcant::VulcantImage& getLowColor() const;
    Vulcant::VulcantImage& getLowNormal() const;
    Vulcant::VulcantImage& getLowDepth() const;
    glm::ivec2             getLowResolution() const;

    void compositeIfUsed(Vulcant::VulcantImage& mainColor, Vulcant::VulcantImage& mainNormal, Vulcant::VulcantImage& mainDepth);

  private:
    void ensureLowResTargets(const glm::ivec2& targetRes);
    void ensureClearPipeline();
    void ensureCompositePipeline(Vulcant::VulcantImage& mainColor, Vulcant::VulcantImage& mainNormal, Vulcant::VulcantImage& mainDepth);

    static bool matricesDiffer(const glm::mat4& a, const glm::mat4& b);

    Vulcant::VulcantDevice& device;

    std::unique_ptr<Vulcant::VulcantImage>           lowColor;
    std::unique_ptr<Vulcant::VulcantImage>           lowNormal;
    std::unique_ptr<Vulcant::VulcantImage>           lowDepth;
    std::unique_ptr<Vulcant::VulcantShader>          clearVertShader;
    std::unique_ptr<Vulcant::VulcantShader>          clearFragShader;
    std::unique_ptr<Vulcant::VulcantGraphicPipeline> clearPipeline;
    std::unique_ptr<Vulcant::VulcantShader>          compositeVertShader;
    std::unique_ptr<Vulcant::VulcantShader>          compositeFragShader;
    std::unique_ptr<Vulcant::VulcantGraphicPipeline> compositePipeline;
    std::unique_ptr<Vulcant::VulcantSet>             compositeSet;
    std::unique_ptr<Vulcant::VulcantBuffer>          fullscreenVertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          fullscreenIndirectBuffer;
    std::unique_ptr<Vulcant::VulcantGraphicCommand>  cmd;

    const Vulcant::VulcantImage* lastMainColor = nullptr;
    glm::ivec2                   viewportRes{ 0, 0 };
    glm::ivec2                   lowRes{ 0, 0 };

    glm::mat4                             lastViewMatrix{ 1.0f };
    glm::mat4                             lastProjMatrix{ 1.0f };
    size_t                                lastStateRevision = 0;
    bool                                  hasPrevFrame      = false;
    std::chrono::steady_clock::time_point lastFrameTime;
    std::chrono::steady_clock::time_point lastActivityTime;
    std::chrono::steady_clock::time_point lastTierChangeTime;

    float    smoothedFrameMs      = 16.6f;
    uint32_t interactiveTier      = 0u;
    uint32_t activeTier           = 0u;
    bool     hadSdfLastFrame      = false;
    bool     sdfRenderedThisFrame = false;
    bool     lowResClearedThisFrm = false;
};
