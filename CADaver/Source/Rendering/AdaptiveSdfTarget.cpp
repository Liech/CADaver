#include "Rendering/AdaptiveSdfTarget.h"

#include "Vulcant/Interface/Graphic/VulcantCullMode.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicCommand.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicPipeline.h"
#include "Vulcant/Interface/Graphic/VulcantRasterizationConfig.h"
#include "Vulcant/Interface/Resource/VulcantBuffer.h"
#include "Vulcant/Interface/Resource/VulcantImage.h"
#include "Vulcant/Interface/Resource/VulcantImageFormat.h"
#include "Vulcant/Interface/Resource/VulcantImageUsage.h"
#include "Vulcant/Interface/Resource/VulcantResource.h"
#include "Vulcant/Interface/Resource/VulcantSet.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/VulcantShader.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace
{
    struct AdaptiveSdfTier
    {
        float resScale;
        float stepFactor;
        float epsilonFactor;
    };

    const std::array<AdaptiveSdfTier, 5> kTiers = {
        { { 1.00f, 1.00f, 1.00f },
          { 0.70f, 0.85f, 1.50f },
          { 0.50f, 0.70f, 2.20f },
          { 0.35f, 0.55f, 3.00f },
          { 0.25f, 0.45f, 4.00f } }
    };
}

AdaptiveSdfTarget::AdaptiveSdfTarget(Vulcant::VulcantDevice& deviceInput)
  : device(deviceInput)
{
    auto now           = std::chrono::steady_clock::now();
    lastFrameTime      = now;
    lastActivityTime   = now;
    lastTierChangeTime = now;
}

AdaptiveSdfTarget::~AdaptiveSdfTarget()
{
    if (cmd)
    {
        cmd->wait();
        cmd.reset();
    }
    compositeSet.reset();
    compositePipeline.reset();
    clearPipeline.reset();
    compositeFragShader.reset();
    compositeVertShader.reset();
    clearFragShader.reset();
    clearVertShader.reset();
    fullscreenIndirectBuffer.reset();
    fullscreenVertexBuffer.reset();
    lowDepth.reset();
    lowNormal.reset();
    lowColor.reset();
}

bool AdaptiveSdfTarget::matricesDiffer(const glm::mat4& a, const glm::mat4& b)
{
    for (int col = 0; col < 4; col++)
    {
        for (int row = 0; row < 4; row++)
        {
            if (std::abs(a[col][row] - b[col][row]) > 1e-5f)
            {
                return true;
            }
        }
    }
    return false;
}

void AdaptiveSdfTarget::beginFrame(const Vulcant::Toolkit::SceneData& sceneData, size_t stateRevision, const glm::ivec2& viewportResolution)
{
    auto now             = std::chrono::steady_clock::now();
    viewportRes          = viewportResolution;
    hadSdfLastFrame      = sdfRenderedThisFrame;
    sdfRenderedThisFrame = false;
    lowResClearedThisFrm = false;

    if (!hasPrevFrame)
    {
        hasPrevFrame       = true;
        lastFrameTime      = now;
        lastActivityTime   = now;
        lastTierChangeTime = now;
        lastViewMatrix     = sceneData.viewMatrix;
        lastProjMatrix     = sceneData.projectionMatrix;
        lastStateRevision  = stateRevision;
        activeTier         = 0u;
        return;
    }

    float frameMs = std::chrono::duration<float, std::milli>(now - lastFrameTime).count();
    lastFrameTime = now;
    frameMs       = std::clamp(frameMs, 1.0f, 200.0f);

    bool moved = matricesDiffer(sceneData.viewMatrix, lastViewMatrix) || matricesDiffer(sceneData.projectionMatrix, lastProjMatrix) || (stateRevision != lastStateRevision);
    if (moved)
    {
        lastViewMatrix    = sceneData.viewMatrix;
        lastProjMatrix    = sceneData.projectionMatrix;
        lastStateRevision = stateRevision;
        lastActivityTime  = now;
    }

    float idleMs = std::chrono::duration<float, std::milli>(now - lastActivityTime).count();
    bool  isIdle = (idleMs >= 250.0f);

    if (isIdle)
    {
        // Always sharpen to full 100% quality when camera and scene are resting.
        activeTier = 0u;
        return;
    }

    if (hadSdfLastFrame)
    {
        smoothedFrameMs = smoothedFrameMs * 0.65f + frameMs * 0.35f;
        float sinceTier = std::chrono::duration<float, std::milli>(now - lastTierChangeTime).count();

        if (interactiveTier + 1u < static_cast<uint32_t>(kTiers.size()))
        {
            bool emergencyDegrade = (smoothedFrameMs > 28.0f) && (sinceTier >= 80.0f);
            bool normalDegrade    = (smoothedFrameMs > 19.0f) && (sinceTier >= 160.0f);
            if (emergencyDegrade || normalDegrade)
            {
                interactiveTier++;
                lastTierChangeTime = now;
            }
        }
        if (interactiveTier > 0u && smoothedFrameMs < 13.0f && sinceTier >= 450.0f)
        {
            interactiveTier--;
            lastTierChangeTime = now;
        }
    }

    activeTier = interactiveTier;
}

void AdaptiveSdfTarget::invalidatePipelines()
{
    if (cmd)
    {
        cmd->wait();
    }
    compositeSet.reset();
    compositePipeline.reset();
    clearPipeline.reset();
    lastMainColor = nullptr;
}

bool AdaptiveSdfTarget::isLowResActive() const
{
    return activeTier > 0u && viewportRes.x >= 4 && viewportRes.y >= 4;
}

float AdaptiveSdfTarget::getResolutionScale() const
{
    return kTiers[activeTier].resScale;
}

float AdaptiveSdfTarget::getStepScaleFactor() const
{
    return kTiers[activeTier].stepFactor;
}

float AdaptiveSdfTarget::getEpsilonFactor() const
{
    return kTiers[activeTier].epsilonFactor;
}

void AdaptiveSdfTarget::markSdfRendered()
{
    sdfRenderedThisFrame = true;
}

void AdaptiveSdfTarget::ensureLowResTargets(const glm::ivec2& targetRes)
{
    if (lowColor && lowNormal && lowDepth && lowRes == targetRes)
    {
        return;
    }

    if (cmd)
    {
        cmd->wait();
    }
    compositeSet.reset();
    clearPipeline.reset();

    lowRes    = targetRes;
    lowColor  = device.createImage(static_cast<uint32_t>(lowRes.x), static_cast<uint32_t>(lowRes.y), 1, Vulcant::VulcantImageFormat::R32G32B32A32_SFLOAT);
    lowNormal = device.createImage(static_cast<uint32_t>(lowRes.x), static_cast<uint32_t>(lowRes.y), 1, Vulcant::VulcantImageFormat::R32G32B32A32_SFLOAT);
    lowDepth  = device.createImage(static_cast<uint32_t>(lowRes.x), static_cast<uint32_t>(lowRes.y), 1, Vulcant::VulcantImageFormat::D32_SFLOAT);
    lowColor->setUsage(Vulcant::VulcantImageUsage::SampleOnly);
    lowNormal->setUsage(Vulcant::VulcantImageUsage::SampleOnly);
}

void AdaptiveSdfTarget::ensureClearPipeline()
{
    if (!clearVertShader)
    {
        clearVertShader = device.createSlangShader(R"SLANG(
[shader("vertex")]
float4 main(uint id : SV_VertexID) : SV_Position
{
    return float4(0.0, 0.0, 0.0, 1.0);
}
)SLANG");
    }
    if (!clearFragShader)
    {
        clearFragShader = device.createSlangShader(R"SLANG(
struct Out
{
    float4 color  : SV_Target0;
    float4 normal : SV_Target1;
};

[shader("fragment")]
Out main()
{
    Out o;
    o.color  = float4(0.0, 0.0, 0.0, 0.0);
    o.normal = float4(0.0, 0.0, 0.0, 1.0);
    return o;
}
)SLANG");
    }
    if (!clearPipeline)
    {
        Vulcant::VulcantRasterizationConfig cfg;
        cfg.setClear(true);
        clearPipeline = device.createVulcanGraphicPipeline({ clearFragShader.get(), clearVertShader.get() }, { lowColor.get(), lowNormal.get() }, lowDepth.get(), nullptr, cfg);
    }
    if (!cmd)
    {
        cmd = device.createGraphicCommand();
    }
}

void AdaptiveSdfTarget::prepareLowResPass()
{
    if (!isLowResActive())
    {
        return;
    }

    float      scale     = getResolutionScale();
    glm::ivec2 targetRes(std::max(1, static_cast<int>(std::lround(static_cast<float>(viewportRes.x) * scale))),
                         std::max(1, static_cast<int>(std::lround(static_cast<float>(viewportRes.y) * scale))));
    ensureLowResTargets(targetRes);

    if (lowResClearedThisFrm)
    {
        return;
    }

    ensureClearPipeline();
    cmd->wait();
    cmd->startRecord();
    cmd->setClearColor(glm::vec4(0.0f, 0.0f, 0.0f, 0.0f));
    cmd->beginRendering(*clearPipeline);
    cmd->endRendering();
    cmd->endRecord();
    cmd->runAsync();
    cmd->wait();

    lowResClearedThisFrm = true;
}

Vulcant::VulcantImage& AdaptiveSdfTarget::getLowColor() const
{
    return *lowColor;
}

Vulcant::VulcantImage& AdaptiveSdfTarget::getLowNormal() const
{
    return *lowNormal;
}

Vulcant::VulcantImage& AdaptiveSdfTarget::getLowDepth() const
{
    return *lowDepth;
}

glm::ivec2 AdaptiveSdfTarget::getLowResolution() const
{
    return lowRes;
}

void AdaptiveSdfTarget::ensureCompositePipeline(Vulcant::VulcantImage& mainColor, Vulcant::VulcantImage& mainNormal, Vulcant::VulcantImage& mainDepth)
{
    if (!fullscreenVertexBuffer)
    {
        const std::array<glm::vec3, 3> tri = {
            glm::vec3(-1.0f, -1.0f, 0.0f),
            glm::vec3(3.0f, -1.0f, 0.0f),
            glm::vec3(-1.0f, 3.0f, 0.0f)
        };
        fullscreenVertexBuffer = device.createVertexBuffer(tri.size(), sizeof(glm::vec3), false);
        fullscreenVertexBuffer->uploadToGPU(tri.data(), tri.size(), 0);
    }
    if (!fullscreenIndirectBuffer)
    {
        fullscreenIndirectBuffer = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);
        uint32_t drawCmd[4]      = { 3u, 1u, 0u, 0u };
        fullscreenIndirectBuffer->uploadToGPU(drawCmd, 1);
    }
    if (!compositeVertShader)
    {
        compositeVertShader = device.createSlangShader(R"SLANG(
struct VertexInput
{
    float3 pos : POSITION;
};

struct VertexOutput
{
    float4 position : SV_Position;
    float2 uv       : TEXCOORD0;
};

[shader("vertex")]
VertexOutput main(VertexInput input)
{
    VertexOutput output;
    output.position = float4(input.pos.xy, 0.0, 1.0);
    output.uv       = input.pos.xy * 0.5 + 0.5;
    return output;
}
)SLANG");
    }
    if (!compositeFragShader)
    {
        compositeFragShader = device.createSlangShader(R"SLANG(
[[vk::binding(0, 0)]] Sampler2D lowColor;
[[vk::binding(1, 0)]] Sampler2D lowNormal;

struct FragmentInput
{
    float4 position : SV_Position;
    float2 uv       : TEXCOORD0;
};

struct FragmentOutput
{
    float4 color  : SV_Target0;
    float4 normal : SV_Target1;
    float  depth  : SV_Depth;
};

[shader("fragment")]
FragmentOutput main(FragmentInput input)
{
    uint w = 1u;
    uint h = 1u;
    lowColor.GetDimensions(w, h);
    float2 dims     = max(float2(float(w), float(h)), float2(1.0));
    float2 maxCoord = dims - float2(1.0);

    float2 texPos = input.uv * dims - float2(0.5);
    float2 base   = floor(texPos);
    float2 f      = frac(texPos);

    float2 uv00 = (clamp(base + float2(0.0, 0.0), float2(0.0), maxCoord) + float2(0.5)) / dims;
    float2 uv10 = (clamp(base + float2(1.0, 0.0), float2(0.0), maxCoord) + float2(0.5)) / dims;
    float2 uv01 = (clamp(base + float2(0.0, 1.0), float2(0.0), maxCoord) + float2(0.5)) / dims;
    float2 uv11 = (clamp(base + float2(1.0, 1.0), float2(0.0), maxCoord) + float2(0.5)) / dims;

    float4 c00 = lowColor.SampleLevel(uv00, 0.0);
    float4 c10 = lowColor.SampleLevel(uv10, 0.0);
    float4 c01 = lowColor.SampleLevel(uv01, 0.0);
    float4 c11 = lowColor.SampleLevel(uv11, 0.0);

    float4 n00 = lowNormal.SampleLevel(uv00, 0.0);
    float4 n10 = lowNormal.SampleLevel(uv10, 0.0);
    float4 n01 = lowNormal.SampleLevel(uv01, 0.0);
    float4 n11 = lowNormal.SampleLevel(uv11, 0.0);

    float w00 = (1.0 - f.x) * (1.0 - f.y) * (c00.a > 0.5 ? 1.0 : 0.0);
    float w10 = f.x * (1.0 - f.y) * (c10.a > 0.5 ? 1.0 : 0.0);
    float w01 = (1.0 - f.x) * f.y * (c01.a > 0.5 ? 1.0 : 0.0);
    float w11 = f.x * f.y * (c11.a > 0.5 ? 1.0 : 0.0);

    float totalW = w00 + w10 + w01 + w11;
    if (totalW < 0.01)
    {
        discard;
    }

    float3 col  = (c00.rgb * w00 + c10.rgb * w10 + c01.rgb * w01 + c11.rgb * w11) / totalW;
    float3 norm = (n00.rgb * w00 + n10.rgb * w10 + n01.rgb * w01 + n11.rgb * w11) / totalW;

    float bestW = -1.0;
    float depth = 1.0;
    if (w00 > bestW) { bestW = w00; depth = n00.a; }
    if (w10 > bestW) { bestW = w10; depth = n10.a; }
    if (w01 > bestW) { bestW = w01; depth = n01.a; }
    if (w11 > bestW) { bestW = w11; depth = n11.a; }

    FragmentOutput output;
    output.color  = float4(col, 1.0);
    output.normal = float4(norm, 1.0);
    output.depth  = depth;
    return output;
}
)SLANG");
    }

    if (lastMainColor != &mainColor)
    {
        compositePipeline.reset();
        lastMainColor = &mainColor;
    }

    if (!compositePipeline)
    {
        Vulcant::VulcantRasterizationConfig cfg;
        cfg.setCullMode(Vulcant::VulcantCullMode::None);
        cfg.setClear(false);
        compositePipeline = device.createVulcanGraphicPipeline({ compositeFragShader.get(), compositeVertShader.get() }, { &mainColor, &mainNormal }, &mainDepth, nullptr, cfg);
    }

    if (!compositeSet)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ lowColor->asResource(), lowNormal->asResource() });
        compositeSet = device.createSet(sets, *compositeFragShader);
    }

    if (!cmd)
    {
        cmd = device.createGraphicCommand();
    }
}

void AdaptiveSdfTarget::compositeIfUsed(Vulcant::VulcantImage& mainColor, Vulcant::VulcantImage& mainNormal, Vulcant::VulcantImage& mainDepth)
{
    if (!lowResClearedThisFrm || !lowColor || !lowNormal || viewportRes.x <= 0 || viewportRes.y <= 0)
    {
        return;
    }

    ensureCompositePipeline(mainColor, mainNormal, mainDepth);

    cmd->wait();
    cmd->startRecord();
    cmd->addBarrier(*lowColor, Vulcant::VulcantResourceLayout::ShaderReadOnly);
    cmd->addBarrier(*lowNormal, Vulcant::VulcantResourceLayout::ShaderReadOnly);
    cmd->beginRendering(*compositePipeline);
    cmd->setViewportAndScissor(glm::uvec2(static_cast<uint32_t>(viewportRes.x), static_cast<uint32_t>(viewportRes.y)));
    cmd->drawIndirect(*fullscreenIndirectBuffer, compositeSet.get(), fullscreenVertexBuffer.get());
    cmd->endRendering();
    cmd->endRecord();
    cmd->runAsync();
    cmd->wait();
}
