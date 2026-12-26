#include "Rendering/Asset/SdfAssetRenderer.h"

#include "CADacomb/Geometry/SDF/Sdf.h"
#include "CADacombRender/SDFRaycast/SdfRaycastRenderer.h"
#include "Core/BulkView/BulkViewRAII.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/AssetSnapshot.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Vulcant/Toolkit/SceneData.h"
#include "Geometry/Sdf/SdfAsset.h"
#include "Workspace/Preferences/SdfPreferences.h"
#include "Rendering/AdaptiveSdfTarget.h"
#include "Rendering/Renderer.h"
#include "Resources/Material/MaterialResource.h"

#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <iostream>
#include <string>

SdfAssetRenderer::SdfAssetRenderer() {}

SdfAssetRenderer::~SdfAssetRenderer() {}

void SdfAssetRenderer::setAsset(const CADacomb::GUID& assetIdInput)
{
    if (assetIdInput != assetId)
    {
        assetId           = assetIdInput;
        lastStateRevision = std::numeric_limits<size_t>::max();
    }
}

void SdfAssetRenderer::applyInputsFromNode(CADacomb::Sdf& targetSdf, const Polyglot::Node& node)
{
    if (node.contains("numbers"))
    {
        for (const Polyglot::Node& numNode : node["numbers"].asArray())
        {
            targetSdf.addNumber(numNode["name"].asString(), numNode["value"].asDouble());
        }
    }
    if (node.contains("gradients"))
    {
        for (const Polyglot::Node& gradNode : node["gradients"].asArray())
        {
            CADacomb::Interpolation::Gradient gradient = CADacomb::Interpolation::Gradient::fromJson(gradNode["gradient"].toJson());
            targetSdf.addGradient(gradNode["name"].asString(), gradient);
        }
    }
    if (node.contains("curveData") && !node["curveData"].isNull())
    {
        targetSdf.setCurveData(CADacomb::SdfCurveData::fromJson(node["curveData"].toJson()));
    }
    if (node.contains("sdfChildren"))
    {
        for (const Polyglot::Node& childNode : node["sdfChildren"].asArray())
        {
            const Polyglot::Node& fNode = childNode["formula"];
            CADacomb::Formula     childFormula;
            childFormula.setName(fNode["name"].asString());
            childFormula.setHelper(fNode["helper"].asString());
            childFormula.setExpression(fNode["expression"].asString());
            childFormula.setInputCount(static_cast<size_t>(fNode["inputCount"].asInt()));
            childFormula.setOutputCount(static_cast<size_t>(fNode["outputCount"].asInt()));

            glm::dmat4  relInvTransform(1.0);
            const auto& matArr = childNode["relInvTransform"].asArray();
            if (matArr.size() == 16)
            {
                for (int col = 0; col < 4; col++)
                {
                    for (int row = 0; row < 4; row++)
                    {
                        relInvTransform[col][row] = matArr[static_cast<size_t>(col * 4 + row)].asDouble();
                    }
                }
            }

            std::string opStr = childNode.contains("op") ? childNode["op"].asString() : "Add";
            double      smoothness = childNode.contains("smoothness") ? childNode["smoothness"].asDouble() : 0.0;
            bool        enabled    = childNode.contains("enabled") ? childNode["enabled"].asBool() : true;

            CADacomb::Sdf childSdf(childFormula, CADacomb::AABB3());
            childSdf.setSmoothness(smoothness);
            childSdf.setEnabled(enabled);
            applyInputsFromNode(childSdf, childNode["bindings"]);
            if (opStr == "Subtract")
            {
                targetSdf.subtractChild(childNode["name"].asString(), childSdf, relInvTransform);
            }
            else if (opStr == "Intersect")
            {
                targetSdf.intersectChild(childNode["name"].asString(), childSdf, relInvTransform);
            }
            else
            {
                targetSdf.addChild(childNode["name"].asString(), childSdf, relInvTransform);
            }
        }
    }
}

void SdfAssetRenderer::render(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty())
    {
        return;
    }

    size_t currentRevision = projectSnapshot.getStateRevision();
    if (currentRevision != lastStateRevision || !raycastRenderer)
    {
        CADacomb::Sdf resolvedSdf;
        {
            std::unique_ptr<BulkViewRAII> view = assetSnapshot.getBulkView();
            if (!view || !view->isType<SdfAsset>())
            {
                return;
            }
            const SdfAsset& sdfAsset = view->get<SdfAsset>();
            resolvedSdf              = sdfAsset.getSdf();
            uploadedWorldTransform   = sdfAsset.getWorldTransform();
        }
        AssetDetailQuery detailQuery = assetSnapshot.getDetails();

        if (detailQuery.isSuccess())
        {
            const Polyglot::Node& bindingsRes = detailQuery.getData();
            if (bindingsRes.contains("formula"))
            {
                const Polyglot::Node& fNode = bindingsRes["formula"];
                CADacomb::Formula     resolvedFormula;
                resolvedFormula.setName(fNode["name"].asString());
                resolvedFormula.setHelper(fNode["helper"].asString());
                resolvedFormula.setExpression(fNode["expression"].asString());
                resolvedFormula.setInputCount(static_cast<size_t>(fNode["inputCount"].asInt()));
                resolvedFormula.setOutputCount(static_cast<size_t>(fNode["outputCount"].asInt()));
                resolvedSdf.setFormula(resolvedFormula);
            }
            applyInputsFromNode(resolvedSdf, bindingsRes);
            if (bindingsRes.contains("combinedBoundsMin") && bindingsRes.contains("combinedBoundsMax"))
            {
                const auto& bmin = bindingsRes["combinedBoundsMin"].asArray();
                const auto& bmax = bindingsRes["combinedBoundsMax"].asArray();
                if (bmin.size() == 3 && bmax.size() == 3)
                {
                    resolvedSdf.setAABB(
                      CADacomb::AABB3(glm::dvec3(bmin[0].asDouble(), bmin[1].asDouble(), bmin[2].asDouble()), glm::dvec3(bmax[0].asDouble(), bmax[1].asDouble(), bmax[2].asDouble())));
                }
            }
        }

        cachedBounds = resolvedSdf.getAABB();

        if (!raycastRenderer)
        {
            raycastRenderer = std::make_unique<CADacomb::Render::SdfRaycastRenderer>(renderer.getDevice());
        }

        std::string error;
        if (!raycastRenderer->setSdf(resolvedSdf, error) && !error.empty())
        {
            std::cerr << "SdfAssetRenderer shader error: " << error << std::endl;
        }

        lastStateRevision = currentRevision;
    }

    if (!raycastRenderer || !raycastRenderer->isReady())
    {
        return;
    }

    const SdfPreferences& sdfPrefs       = projectSnapshot.getPreferences().getSdfPreferences();
    AdaptiveSdfTarget&    adaptiveTarget = renderer.getAdaptiveSdfTarget();
    adaptiveTarget.markSdfRendered();

    glm::vec3 baseColor(0.75f, 0.78f, 0.82f);
    if (std::optional<AssetSnapshot> materialSnap = projectSnapshot.findLinkedAsset(assetId, "Material"); materialSnap.has_value())
    {
        std::unique_ptr<BulkViewRAII> materialView = materialSnap->getBulkView();
        if (materialView && materialView->isType<MaterialResource>())
        {
            baseColor = materialView->get<MaterialResource>().getColor();
        }
    }
    uint32_t  effectiveMaxSteps = std::max(16u, static_cast<uint32_t>(std::lround(static_cast<float>(sdfPrefs.getMaxSteps()) * adaptiveTarget.getStepScaleFactor())));
    float     effectiveHitEps   = static_cast<float>(sdfPrefs.getHitEpsilon()) * adaptiveTarget.getEpsilonFactor();

    if (adaptiveTarget.isLowResActive())
    {
        adaptiveTarget.prepareLowResPass();
        Vulcant::Toolkit::SceneData scaledScene = sceneData;
        glm::ivec2                  lowRes      = adaptiveTarget.getLowResolution();
        scaledScene.resolution                  = glm::vec2(static_cast<float>(lowRes.x), static_cast<float>(lowRes.y));

        raycastRenderer->render(adaptiveTarget.getLowColor(),
                                adaptiveTarget.getLowNormal(),
                                adaptiveTarget.getLowDepth(),
                                scaledScene,
                                cachedBounds,
                                uploadedWorldTransform,
                                baseColor,
                                effectiveMaxSteps,
                                effectiveHitEps,
                                static_cast<float>(sdfPrefs.getStepScale()),
                                static_cast<float>(sdfPrefs.getNormalEpsilon()),
                                static_cast<float>(sdfPrefs.getAmbientStrength()));
    }
    else
    {
        raycastRenderer->render(renderer.getColor(),
                                renderer.getNormal(),
                                renderer.getDepth(),
                                sceneData,
                                cachedBounds,
                                uploadedWorldTransform,
                                baseColor,
                                effectiveMaxSteps,
                                effectiveHitEps,
                                static_cast<float>(sdfPrefs.getStepScale()),
                                static_cast<float>(sdfPrefs.getNormalEpsilon()),
                                static_cast<float>(sdfPrefs.getAmbientStrength()));
    }
}
