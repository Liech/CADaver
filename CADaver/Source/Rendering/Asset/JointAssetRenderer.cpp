#include "Rendering/Asset/JointAssetRenderer.h"

#include "CAD/CadOutline_frag.h"
#include "CAD/CadOutline_vert.h"
#include "CADacomb/Physics/Joint/JointAxis.h"
#include "CADacomb/Physics/Joint/JointDofMode.h"
#include "CADacomb/Physics/Joint/JointMotorMode.h"
#include "CADacomb/Physics/Joint/JointPreset.h"
#include "CADacomb/Physics/Joint/JointSwingType.h"
#include "Database/Asset/Joint/JointAsset.h"
#include "Database/Selection/Selection.h"
#include "Execution/GatedDatabase.h"
#include "Rendering/Renderer.h"
#include "Vulcant/Interface/Graphic/VulcantCullMode.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicCommand.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicPipeline.h"
#include "Vulcant/Interface/Graphic/VulcantRasterizationConfig.h"
#include "Vulcant/Interface/Resource/VulcantBuffer.h"
#include "Vulcant/Interface/Resource/VulcantImage.h"
#include "Vulcant/Interface/Resource/VulcantResource.h"
#include "Vulcant/Interface/Resource/VulcantSet.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/VulcantShader.h"

#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>
#include <sstream>

JointAssetRenderer::JointAssetRenderer() {}

JointAssetRenderer::~JointAssetRenderer()
{
    if (drawCmd)
    {
        drawCmd->wait();
        drawCmd.reset();
    }
    invalidatePipeline();
}

void JointAssetRenderer::setAsset(const std::shared_ptr<const Asset>& newAsset)
{
    asset = std::dynamic_pointer_cast<const JointAsset>(newAsset);
    dirty = true;
}

void JointAssetRenderer::initializeResources(Renderer& renderer)
{
    Vulcant::VulcantDevice& device = renderer.getDevice();
    sceneDataUbo                   = device.createUniform(1, sizeof(Vulcant::Toolkit::SceneData));
    outlineParamsUbo               = device.createUniform(1, sizeof(AssetOutlineParams));
    indirectBuffer                 = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);

    auto oVertSpirv   = std::vector<uint32_t>(CadOutline_vert_spirv, CadOutline_vert_spirv + CadOutline_vert_spirv_sizeInBytes / sizeof(uint32_t));
    auto oFragSpirv   = std::vector<uint32_t>(CadOutline_frag_spirv, CadOutline_frag_spirv + CadOutline_frag_spirv_sizeInBytes / sizeof(uint32_t));
    outlineVertShader = device.createShader(oVertSpirv);
    outlineFragShader = device.createShader(oFragSpirv);

    drawCmd = device.createGraphicCommand();
}

void JointAssetRenderer::ensurePipeline(Renderer& renderer)
{
    Vulcant::VulcantDevice&             device           = renderer.getDevice();
    std::vector<Vulcant::VulcantImage*> colorAttachments = { &renderer.getColor(), &renderer.getNormal() };

    if (!outlinePipeline)
    {
        std::vector<Vulcant::VulcantShader*> shaders = { outlineFragShader.get(), outlineVertShader.get() };
        Vulcant::VulcantRasterizationConfig  rasterConfig;
        rasterConfig.setCullMode(Vulcant::VulcantCullMode::None);
        rasterConfig.setClear(false);
        outlinePipeline = device.createVulcanGraphicPipeline(shaders, colorAttachments, &renderer.getDepth(), nullptr, rasterConfig);
    }

    if (!outlineDescriptorSet)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ sceneDataUbo->asResource(), outlineParamsUbo->asResource() });
        outlineDescriptorSet = device.createSet(sets, *outlineFragShader);
    }
}

void JointAssetRenderer::invalidatePipeline()
{
    outlineDescriptorSet.reset();
    outlinePipeline.reset();
}

void JointAssetRenderer::resolveJointState(GatedDatabase& gatedDatabase)
{
    for (size_t i = 0; i < 6; i++)
    {
        hardLimits[i] = CADacomb::Physics::HardLimit::makeLocked();
        softLimits[i] = CADacomb::Physics::SoftLimit();
        motors[i]     = CADacomb::Physics::JointMotor::makeOff();
    }
    breakable = false;

    if (!asset)
    {
        return;
    }

    CADacomb::Physics::JointPreset preset = asset->getPreset();
    if (preset == CADacomb::Physics::JointPreset::Hinge)
    {
        hardLimits[CADacomb::Physics::jointAxisIndex(CADacomb::Physics::JointAxis::AngularZ)] = CADacomb::Physics::HardLimit::makeFree();
    }
    else if (preset == CADacomb::Physics::JointPreset::Slider)
    {
        hardLimits[CADacomb::Physics::jointAxisIndex(CADacomb::Physics::JointAxis::LinearX)] = CADacomb::Physics::HardLimit::makeFree();
    }
    else if (preset == CADacomb::Physics::JointPreset::BallSocket)
    {
        hardLimits[CADacomb::Physics::jointAxisIndex(CADacomb::Physics::JointAxis::AngularX)] = CADacomb::Physics::HardLimit::makeFree();
        hardLimits[CADacomb::Physics::jointAxisIndex(CADacomb::Physics::JointAxis::AngularY)] = CADacomb::Physics::HardLimit::makeFree();
        hardLimits[CADacomb::Physics::jointAxisIndex(CADacomb::Physics::JointAxis::AngularZ)] = CADacomb::Physics::HardLimit::makeFree();
    }
    else if (preset == CADacomb::Physics::JointPreset::SwingTwistCone)
    {
        hardLimits[CADacomb::Physics::jointAxisIndex(CADacomb::Physics::JointAxis::AngularX)] = CADacomb::Physics::HardLimit::makeFree();
        hardLimits[CADacomb::Physics::jointAxisIndex(CADacomb::Physics::JointAxis::AngularY)] = CADacomb::Physics::HardLimit::makeLimited(-0.75, 0.75);
        hardLimits[CADacomb::Physics::jointAxisIndex(CADacomb::Physics::JointAxis::AngularZ)] = CADacomb::Physics::HardLimit::makeLimited(-0.75, 0.75);
    }
    else if (preset == CADacomb::Physics::JointPreset::Free)
    {
        for (size_t i = 0; i < 6; i++)
        {
            hardLimits[i] = CADacomb::Physics::HardLimit::makeFree();
        }
    }

    std::string    jointId  = asset->getId().toString();
    nlohmann::json connsRes = gatedDatabase
                                .execute({
                                  {    "type", "GetNodeConnections" },
                                  { "version",                    1 },
                                  {    "node",              jointId }
    })
                                .toJson();
    if (connsRes.value("type", "") != "GetNodeConnections")
    {
        return;
    }

    for (const nlohmann::json& conn : connsRes.at("connections"))
    {
        if (conn.value("Mode", "") != "Link" || conn.value("ParentNodeId", "") != jointId)
        {
            continue;
        }
        std::string childId = conn.value("ChildNodeId", "");
        if (childId.empty())
        {
            continue;
        }

        nlohmann::json limitRes = gatedDatabase
                                    .execute({
                                      {    "type", "GetJointLimit" },
                                      { "version",               1 },
                                      {   "asset",         childId }
        })
                                    .toJson();
        if (limitRes.value("type", "") == "GetJointLimit")
        {
            size_t                          idx  = CADacomb::Physics::jointAxisIndex(CADacomb::Physics::jointAxisFromString(limitRes.at("axis").get<std::string>()));
            CADacomb::Physics::JointDofMode mode = CADacomb::Physics::jointDofModeFromString(limitRes.at("hardMode").get<std::string>());
            if (mode == CADacomb::Physics::JointDofMode::Free)
            {
                hardLimits[idx] = CADacomb::Physics::HardLimit::makeFree();
            }
            else if (mode == CADacomb::Physics::JointDofMode::Limited)
            {
                hardLimits[idx] = CADacomb::Physics::HardLimit::makeLimited(limitRes.at("hardMin").get<double>(), limitRes.at("hardMax").get<double>());
            }
            else
            {
                hardLimits[idx] = CADacomb::Physics::HardLimit::makeLocked();
            }

            if (limitRes.value("softEnabled", false))
            {
                softLimits[idx] = CADacomb::Physics::SoftLimit(
                  limitRes.at("softMin").get<double>(), limitRes.at("softMax").get<double>(), limitRes.at("softStiffness").get<double>(), limitRes.at("softDamping").get<double>());
            }
            continue;
        }

        nlohmann::json motorRes = gatedDatabase
                                    .execute({
                                      {    "type", "GetJointMotor" },
                                      { "version",               1 },
                                      {   "asset",         childId }
        })
                                    .toJson();
        if (motorRes.value("type", "") == "GetJointMotor")
        {
            size_t                            idx  = CADacomb::Physics::jointAxisIndex(CADacomb::Physics::jointAxisFromString(motorRes.at("axis").get<std::string>()));
            CADacomb::Physics::JointMotorMode mode = CADacomb::Physics::jointMotorModeFromString(motorRes.at("mode").get<std::string>());
            if (mode == CADacomb::Physics::JointMotorMode::Position)
            {
                motors[idx] = CADacomb::Physics::JointMotor::makePosition(
                  motorRes.at("targetPosition").get<double>(), motorRes.at("stiffness").get<double>(), motorRes.at("damping").get<double>(), motorRes.at("maxForce").get<double>());
            }
            else if (mode == CADacomb::Physics::JointMotorMode::Velocity)
            {
                motors[idx] = CADacomb::Physics::JointMotor::makeVelocity(motorRes.at("targetVelocity").get<double>(), motorRes.at("maxForce").get<double>());
            }
            continue;
        }

        nlohmann::json breakRes = gatedDatabase
                                    .execute({
                                      {    "type", "GetJointBreak" },
                                      { "version",               1 },
                                      {   "asset",         childId }
        })
                                    .toJson();
        if (breakRes.value("type", "") == "GetJointBreak")
        {
            bool   en = breakRes.value("enabled", false);
            double mf = breakRes.value("maxForce", 0.0);
            double mt = breakRes.value("maxTorque", 0.0);
            if (en && (mf > 0.0 || mt > 0.0))
            {
                breakable = true;
            }
        }
    }
}

std::string JointAssetRenderer::buildStateSignature() const
{
    if (!asset)
    {
        return "";
    }
    std::ostringstream ss;
    ss << static_cast<int>(asset->getPreset()) << '|' << static_cast<int>(asset->getSwingType()) << '|' << (asset->isEnabled() ? 1 : 0) << '|' << (breakable ? 1 : 0);
    for (size_t i = 0; i < 6; i++)
    {
        ss << '|' << static_cast<int>(hardLimits[i].getMode()) << ',' << hardLimits[i].getMin() << ',' << hardLimits[i].getMax();
        ss << ',' << (softLimits[i].isEnabled() ? 1 : 0) << ',' << softLimits[i].getMin() << ',' << softLimits[i].getMax();
        ss << ',' << static_cast<int>(motors[i].getMode()) << ',' << motors[i].getTargetPosition() << ',' << motors[i].getTargetVelocity();
    }
    return ss.str();
}

void JointAssetRenderer::appendOutlineQuad(const glm::vec3& p0, const glm::vec3& p1)
{
    if (glm::length(p1 - p0) < 1e-7f)
    {
        return;
    }

    Vulcant::Toolkit::MeshVertex v00{ p0, p1, glm::vec3(-1.0f, 0.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v01{ p0, p1, glm::vec3(1.0f, 0.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v10{ p1, p0, glm::vec3(1.0f, 0.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v11{ p1, p0, glm::vec3(-1.0f, 0.0f, 0.0f) };

    cachedVertices.push_back(v00);
    cachedVertices.push_back(v01);
    cachedVertices.push_back(v11);

    cachedVertices.push_back(v00);
    cachedVertices.push_back(v11);
    cachedVertices.push_back(v10);
}

void JointAssetRenderer::appendArc(const glm::vec3& axisA, const glm::vec3& axisB, float radius, float startAngle, float endAngle, int segments)
{
    if (segments < 1)
    {
        return;
    }
    float span = endAngle - startAngle;
    for (int i = 0; i < segments; i++)
    {
        float     a0 = startAngle + span * static_cast<float>(i) / static_cast<float>(segments);
        float     a1 = startAngle + span * static_cast<float>(i + 1) / static_cast<float>(segments);
        glm::vec3 p0 = (axisA * std::cos(a0) + axisB * std::sin(a0)) * radius;
        glm::vec3 p1 = (axisA * std::cos(a1) + axisB * std::sin(a1)) * radius;
        appendOutlineQuad(p0, p1);
    }
}

void JointAssetRenderer::appendCircle(const glm::vec3& axisA, const glm::vec3& axisB, float radius, int segments)
{
    appendArc(axisA, axisB, radius, 0.0f, 6.28318530718f, segments);
}

void JointAssetRenderer::appendBox(float h)
{
    glm::vec3 c[8] = { glm::vec3(-h, -h, -h), glm::vec3(h, -h, -h), glm::vec3(h, h, -h), glm::vec3(-h, h, -h), glm::vec3(-h, -h, h), glm::vec3(h, -h, h), glm::vec3(h, h, h), glm::vec3(-h, h, h) };
    const int edges[12][2] = {
        { 0, 1 },
        { 1, 2 },
        { 2, 3 },
        { 3, 0 },
        { 4, 5 },
        { 5, 6 },
        { 6, 7 },
        { 7, 4 },
        { 0, 4 },
        { 1, 5 },
        { 2, 6 },
        { 3, 7 }
    };
    for (int i = 0; i < 12; i++)
    {
        appendOutlineQuad(c[edges[i][0]], c[edges[i][1]]);
    }
}

void JointAssetRenderer::appendOctahedron(float r)
{
    glm::vec3 px(r, 0.0f, 0.0f);
    glm::vec3 nx(-r, 0.0f, 0.0f);
    glm::vec3 py(0.0f, r, 0.0f);
    glm::vec3 ny(0.0f, -r, 0.0f);
    glm::vec3 pz(0.0f, 0.0f, r);
    glm::vec3 nz(0.0f, 0.0f, -r);

    appendOutlineQuad(px, py);
    appendOutlineQuad(py, nx);
    appendOutlineQuad(nx, ny);
    appendOutlineQuad(ny, px);
    appendOutlineQuad(pz, px);
    appendOutlineQuad(pz, py);
    appendOutlineQuad(pz, nx);
    appendOutlineQuad(pz, ny);
    appendOutlineQuad(nz, px);
    appendOutlineQuad(nz, py);
    appendOutlineQuad(nz, nx);
    appendOutlineQuad(nz, ny);
}

void JointAssetRenderer::appendLinearAxis(int axisIndex, const glm::vec3& dir, const glm::vec3& perpA, const glm::vec3& perpB)
{
    const CADacomb::Physics::HardLimit&  hard  = hardLimits[axisIndex];
    const CADacomb::Physics::SoftLimit&  soft  = softLimits[axisIndex];
    const CADacomb::Physics::JointMotor& motor = motors[axisIndex];

    if (hard.getMode() == CADacomb::Physics::JointDofMode::Free)
    {
        float halfLen = 0.30f;
        float arrow   = 0.055f;
        appendOutlineQuad(-dir * halfLen, dir * halfLen);
        appendOutlineQuad(dir * halfLen, dir * (halfLen - arrow) + perpA * (arrow * 0.7f));
        appendOutlineQuad(dir * halfLen, dir * (halfLen - arrow) - perpA * (arrow * 0.7f));
        appendOutlineQuad(-dir * halfLen, -dir * (halfLen - arrow) + perpA * (arrow * 0.7f));
        appendOutlineQuad(-dir * halfLen, -dir * (halfLen - arrow) - perpA * (arrow * 0.7f));
    }
    else if (hard.getMode() == CADacomb::Physics::JointDofMode::Limited)
    {
        float minVal = std::clamp(static_cast<float>(hard.getMin()), -1.5f, 1.5f);
        float maxVal = std::clamp(static_cast<float>(hard.getMax()), -1.5f, 1.5f);
        if (maxVal < minVal)
        {
            std::swap(minVal, maxVal);
        }
        float stopHalf = 0.08f;
        appendOutlineQuad(dir * minVal, dir * maxVal);
        appendOutlineQuad(dir * minVal - perpA * stopHalf, dir * minVal + perpA * stopHalf);
        appendOutlineQuad(dir * minVal - perpB * stopHalf, dir * minVal + perpB * stopHalf);
        appendOutlineQuad(dir * maxVal - perpA * stopHalf, dir * maxVal + perpA * stopHalf);
        appendOutlineQuad(dir * maxVal - perpB * stopHalf, dir * maxVal + perpB * stopHalf);
    }

    if (soft.isEnabled() && hard.getMode() != CADacomb::Physics::JointDofMode::Locked)
    {
        float softMin  = std::clamp(static_cast<float>(soft.getMin()), -1.5f, 1.5f);
        float softMax  = std::clamp(static_cast<float>(soft.getMax()), -1.5f, 1.5f);
        float tickHalf = 0.045f;
        appendOutlineQuad(dir * softMin - perpA * tickHalf, dir * softMin + perpA * tickHalf);
        appendOutlineQuad(dir * softMax - perpA * tickHalf, dir * softMax + perpA * tickHalf);
    }

    if (motor.getMode() == CADacomb::Physics::JointMotorMode::Position)
    {
        float     t = std::clamp(static_cast<float>(motor.getTargetPosition()), -1.5f, 1.5f);
        glm::vec3 c = dir * t;
        float     m = 0.045f;
        appendOutlineQuad(c + perpA * m, c + perpB * m);
        appendOutlineQuad(c + perpB * m, c - perpA * m);
        appendOutlineQuad(c - perpA * m, c - perpB * m);
        appendOutlineQuad(c - perpB * m, c + perpA * m);
    }
    else if (motor.getMode() == CADacomb::Physics::JointMotorMode::Velocity)
    {
        float sign = motor.getTargetVelocity() >= 0.0 ? 1.0f : -1.0f;
        float c    = 0.14f;
        float tip  = 0.05f * sign;
        float wing = 0.045f;
        appendOutlineQuad(dir * (c + tip), dir * c + perpA * wing);
        appendOutlineQuad(dir * (c + tip), dir * c - perpA * wing);
        appendOutlineQuad(dir * (-c + tip), dir * (-c) + perpA * wing);
        appendOutlineQuad(dir * (-c + tip), dir * (-c) - perpA * wing);
    }
}

void JointAssetRenderer::appendAngularAxis(int axisIndex, const glm::vec3& rotAxis, const glm::vec3& planeA, const glm::vec3& planeB)
{
    const CADacomb::Physics::HardLimit&  hard  = hardLimits[axisIndex];
    const CADacomb::Physics::SoftLimit&  soft  = softLimits[axisIndex];
    const CADacomb::Physics::JointMotor& motor = motors[axisIndex];

    float radius = 0.24f;
    if (hard.getMode() == CADacomb::Physics::JointDofMode::Free)
    {
        appendCircle(planeA, planeB, radius, 24);
        appendOutlineQuad(-rotAxis * 0.28f, rotAxis * 0.28f);
    }
    else if (hard.getMode() == CADacomb::Physics::JointDofMode::Limited)
    {
        float minAngle = std::clamp(static_cast<float>(hard.getMin()), -3.14159265f, 3.14159265f);
        float maxAngle = std::clamp(static_cast<float>(hard.getMax()), -3.14159265f, 3.14159265f);
        if (maxAngle < minAngle)
        {
            std::swap(minAngle, maxAngle);
        }
        int segments = std::max(4, static_cast<int>(std::ceil(std::abs(maxAngle - minAngle) / 0.26f)));
        appendArc(planeA, planeB, radius, minAngle, maxAngle, segments);
        glm::vec3 minPt = (planeA * std::cos(minAngle) + planeB * std::sin(minAngle)) * radius;
        glm::vec3 maxPt = (planeA * std::cos(maxAngle) + planeB * std::sin(maxAngle)) * radius;
        appendOutlineQuad(glm::vec3(0.0f), minPt);
        appendOutlineQuad(glm::vec3(0.0f), maxPt);
        appendOutlineQuad(-rotAxis * 0.22f, rotAxis * 0.22f);
    }

    if (soft.isEnabled() && hard.getMode() != CADacomb::Physics::JointDofMode::Locked)
    {
        float softMin    = std::clamp(static_cast<float>(soft.getMin()), -3.14159265f, 3.14159265f);
        float softMax    = std::clamp(static_cast<float>(soft.getMax()), -3.14159265f, 3.14159265f);
        float softRadius = 0.18f;
        int   segments   = std::max(4, static_cast<int>(std::ceil(std::abs(softMax - softMin) / 0.26f)));
        appendArc(planeA, planeB, softRadius, softMin, softMax, segments);
        glm::vec3 sMinDir = planeA * std::cos(softMin) + planeB * std::sin(softMin);
        glm::vec3 sMaxDir = planeA * std::cos(softMax) + planeB * std::sin(softMax);
        appendOutlineQuad(sMinDir * (softRadius - 0.03f), sMinDir * (softRadius + 0.03f));
        appendOutlineQuad(sMaxDir * (softRadius - 0.03f), sMaxDir * (softRadius + 0.03f));
    }

    if (motor.getMode() == CADacomb::Physics::JointMotorMode::Position)
    {
        float     a   = static_cast<float>(motor.getTargetPosition());
        glm::vec3 dir = planeA * std::cos(a) + planeB * std::sin(a);
        glm::vec3 tan = -planeA * std::sin(a) + planeB * std::cos(a);
        glm::vec3 tip = dir * (radius + 0.06f);
        appendOutlineQuad(dir * (radius - 0.02f), tip);
        appendOutlineQuad(tip, dir * (radius + 0.02f) + tan * 0.035f);
        appendOutlineQuad(tip, dir * (radius + 0.02f) - tan * 0.035f);
    }
    else if (motor.getMode() == CADacomb::Physics::JointMotorMode::Velocity)
    {
        float sign = motor.getTargetVelocity() >= 0.0 ? 1.0f : -1.0f;
        for (int k = 0; k < 2; k++)
        {
            float     a   = k == 0 ? 0.0f : 3.14159265f;
            glm::vec3 rad = planeA * std::cos(a) + planeB * std::sin(a);
            glm::vec3 tan = (-planeA * std::sin(a) + planeB * std::cos(a)) * sign;
            glm::vec3 tip = rad * radius + tan * 0.06f;
            appendOutlineQuad(tip, rad * (radius + 0.035f));
            appendOutlineQuad(tip, rad * (radius - 0.035f));
        }
    }
}

void JointAssetRenderer::appendSwingLimitEnvelope()
{
    const CADacomb::Physics::HardLimit& swingY = hardLimits[CADacomb::Physics::jointAxisIndex(CADacomb::Physics::JointAxis::AngularY)];
    const CADacomb::Physics::HardLimit& swingZ = hardLimits[CADacomb::Physics::jointAxisIndex(CADacomb::Physics::JointAxis::AngularZ)];

    float halfY = std::clamp(static_cast<float>(std::max(std::abs(swingY.getMin()), std::abs(swingY.getMax()))), 0.08f, 1.48f);
    float halfZ = std::clamp(static_cast<float>(std::max(std::abs(swingZ.getMin()), std::abs(swingZ.getMax()))), 0.08f, 1.48f);

    float length = 0.28f;
    float rY     = length * std::sin(halfZ);
    float rZ     = length * std::sin(halfY);
    float xBase  = length * std::cos(std::max(halfY, halfZ));

    // Draw symmetric double-cone / double-pyramid centered at (0,0,0) along X so the glyph stays centered on the pivot.
    for (int side = -1; side <= 1; side += 2)
    {
        float xPos = xBase * static_cast<float>(side);
        if (asset->getSwingType() == CADacomb::Physics::JointSwingType::Pyramid)
        {
            glm::vec3 c0(xPos, rY, rZ);
            glm::vec3 c1(xPos, -rY, rZ);
            glm::vec3 c2(xPos, -rY, -rZ);
            glm::vec3 c3(xPos, rY, -rZ);
            appendOutlineQuad(c0, c1);
            appendOutlineQuad(c1, c2);
            appendOutlineQuad(c2, c3);
            appendOutlineQuad(c3, c0);
            appendOutlineQuad(glm::vec3(0.0f), c0);
            appendOutlineQuad(glm::vec3(0.0f), c1);
            appendOutlineQuad(glm::vec3(0.0f), c2);
            appendOutlineQuad(glm::vec3(0.0f), c3);
        }
        else
        {
            const int   segments = 24;
            const float twoPi    = 6.28318530718f;
            for (int i = 0; i < segments; i++)
            {
                float     a0 = twoPi * static_cast<float>(i) / static_cast<float>(segments);
                float     a1 = twoPi * static_cast<float>(i + 1) / static_cast<float>(segments);
                glm::vec3 p0(xPos, std::cos(a0) * rY, std::sin(a0) * rZ);
                glm::vec3 p1(xPos, std::cos(a1) * rY, std::sin(a1) * rZ);
                appendOutlineQuad(p0, p1);
            }
            appendOutlineQuad(glm::vec3(0.0f), glm::vec3(xPos, rY, 0.0f));
            appendOutlineQuad(glm::vec3(0.0f), glm::vec3(xPos, -rY, 0.0f));
            appendOutlineQuad(glm::vec3(0.0f), glm::vec3(xPos, 0.0f, rZ));
            appendOutlineQuad(glm::vec3(0.0f), glm::vec3(xPos, 0.0f, -rZ));
        }
    }
}

void JointAssetRenderer::rebuildGeometry()
{
    cachedVertices.clear();
    vertexCount = 0;

    if (!asset)
    {
        return;
    }

    // Centered pivot hub and symmetric XYZ crosshair at (0,0,0)
    appendOctahedron(0.075f);
    appendOutlineQuad(glm::vec3(-0.11f, 0.0f, 0.0f), glm::vec3(0.11f, 0.0f, 0.0f));
    appendOutlineQuad(glm::vec3(0.0f, -0.11f, 0.0f), glm::vec3(0.0f, 0.11f, 0.0f));
    appendOutlineQuad(glm::vec3(0.0f, 0.0f, -0.11f), glm::vec3(0.0f, 0.0f, 0.11f));

    if (!asset->isEnabled())
    {
        float xLen = 0.18f;
        appendOutlineQuad(glm::vec3(-xLen, -xLen, 0.0f), glm::vec3(xLen, xLen, 0.0f));
        appendOutlineQuad(glm::vec3(-xLen, xLen, 0.0f), glm::vec3(xLen, -xLen, 0.0f));
    }

    if (breakable)
    {
        float b = 0.13f;
        appendOutlineQuad(glm::vec3(b, 0.0f, 0.0f), glm::vec3(0.0f, b, 0.0f));
        appendOutlineQuad(glm::vec3(0.0f, b, 0.0f), glm::vec3(-b, 0.0f, 0.0f));
        appendOutlineQuad(glm::vec3(-b, 0.0f, 0.0f), glm::vec3(0.0f, -b, 0.0f));
        appendOutlineQuad(glm::vec3(0.0f, -b, 0.0f), glm::vec3(b, 0.0f, 0.0f));
    }

    bool anyUnlocked = false;
    for (size_t i = 0; i < 6; i++)
    {
        if (hardLimits[i].getMode() != CADacomb::Physics::JointDofMode::Locked)
        {
            anyUnlocked = true;
            break;
        }
    }

    if (!anyUnlocked)
    {
        appendBox(0.16f);
        vertexCount = static_cast<uint32_t>(cachedVertices.size());
        return;
    }

    appendLinearAxis(0, glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    appendLinearAxis(1, glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    appendLinearAxis(2, glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));

    bool useSwingEnvelope = hardLimits[4].getMode() == CADacomb::Physics::JointDofMode::Limited && hardLimits[5].getMode() == CADacomb::Physics::JointDofMode::Limited;
    appendAngularAxis(3, glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    if (useSwingEnvelope)
    {
        appendSwingLimitEnvelope();
    }
    else
    {
        appendAngularAxis(4, glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        appendAngularAxis(5, glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    }

    vertexCount = static_cast<uint32_t>(cachedVertices.size());
}

void JointAssetRenderer::render(Renderer& renderer, GatedDatabase& gatedDatabase, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!asset)
    {
        return;
    }

    glm::ivec2 targetRes = renderer.getColor().getResolution();
    if (targetRes.x <= 0 || targetRes.y <= 0)
    {
        return;
    }

    if (!outlineVertShader)
    {
        initializeResources(renderer);
        dirty = true;
    }

    if (lastResolution != targetRes)
    {
        invalidatePipeline();
        lastResolution = targetRes;
    }

    resolveJointState(gatedDatabase);
    std::string signature = buildStateSignature();
    if (dirty || signature != lastSignature)
    {
        rebuildGeometry();
        if (vertexCount > 0)
        {
            vertexBuffer = renderer.getDevice().createVertexBuffer(vertexCount, sizeof(Vulcant::Toolkit::MeshVertex), false);
            vertexBuffer->uploadToGPU(cachedVertices.data(), vertexCount, 0);
            uint32_t indirectCmd[4] = { vertexCount, 1u, 0u, 0u };
            indirectBuffer->uploadToGPU(indirectCmd, 1);
        }
        else
        {
            vertexBuffer.reset();
        }
        dirty         = false;
        lastSignature = signature;
    }

    if (vertexCount == 0 || !vertexBuffer || !drawCmd)
    {
        return;
    }

    bool               isSelected = renderer.getSelection().findEntry(asset->getId()) != nullptr;
    glm::vec3          baseColor  = asset->isEnabled() ? glm::vec3(0.20f, 0.85f, 0.85f) : glm::vec3(0.45f, 0.45f, 0.45f);
    glm::vec3          color      = isSelected ? glm::vec3(1.0f, 0.58f, 0.08f) : baseColor;
    AssetOutlineParams outlineParams;
    outlineParams.lineColor    = glm::vec4(color, 1.0f);
    outlineParams.viewportSize = glm::vec2(targetRes);
    outlineParams.setTransformation(asset->getWorldTransform());

    sceneDataUbo->uploadToGPU(&sceneData, 1);
    outlineParamsUbo->uploadToGPU(&outlineParams, 1);

    ensurePipeline(renderer);

    drawCmd->wait();
    drawCmd->startRecord();
    drawCmd->beginRendering(*outlinePipeline);
    drawCmd->setViewportAndScissor(glm::uvec2(targetRes.x, targetRes.y));
    drawCmd->drawIndirect(*indirectBuffer, outlineDescriptorSet.get(), vertexBuffer.get());
    drawCmd->endRendering();
    drawCmd->endRecord();
    drawCmd->runAsync();
    drawCmd->wait();
}
