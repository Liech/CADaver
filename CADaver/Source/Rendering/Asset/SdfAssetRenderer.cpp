#include "Rendering/Asset/SdfAssetRenderer.h"

#include "Database/Asset/Geometry/SdfAsset.h"
#include "Database/Preferences/SdfPreferences.h"
#include "Execution/GatedDatabase.h"
#include "Rendering/Renderer.h"

#include <glm/glm.hpp>
#include <iostream>
#include <string>

SdfAssetRenderer::SdfAssetRenderer() {}

SdfAssetRenderer::SdfAssetRenderer(std::shared_ptr<const SdfAsset> assetInput)
  : asset(std::move(assetInput))
{
}

SdfAssetRenderer::~SdfAssetRenderer() {}

void SdfAssetRenderer::setAsset(const std::shared_ptr<const Asset>& assetInput)
{
    auto sdfAsset = std::dynamic_pointer_cast<const SdfAsset>(assetInput);
    if (sdfAsset != asset)
    {
        asset                 = std::move(sdfAsset);
        lastStateRevision     = std::numeric_limits<size_t>::max();
        cachedIsAttachedChild = false;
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

            CADacomb::Sdf childSdf(childFormula, CADacomb::AABB3());
            applyInputsFromNode(childSdf, childNode["bindings"]);
            targetSdf.addChild(childNode["name"].asString(), childSdf, relInvTransform);
        }
    }
}

void SdfAssetRenderer::render(Renderer& renderer, GatedDatabase& gatedDatabase, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!asset)
    {
        return;
    }

    size_t currentRevision = gatedDatabase.getStateRevision();
    if (currentRevision != lastStateRevision || !raycastRenderer)
    {
        CADacomb::Sdf  resolvedSdf = asset->getSdf();
        Polyglot::Node bindingsRes = gatedDatabase.execute({
          {      "type",          "GetSdfBindings" },
          {   "version",                         1 },
          { "assetGuid", asset->getId().toString() }
        });

        cachedIsAttachedChild = false;
        if (bindingsRes.contains("type") && bindingsRes["type"].asString() == "GetSdfBindings")
        {
            cachedIsAttachedChild = bindingsRes.contains("isAttachedSdfChild") && bindingsRes["isAttachedSdfChild"].asBool();
            if (!cachedIsAttachedChild)
            {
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
        }

        cachedBounds = resolvedSdf.getAABB();

        Polyglot::Node sdfPrefRes = gatedDatabase.execute({
          {    "type", "GetSdfPreferences" },
          { "version",                   1 }
        });
        cachedSdfPrefs            = SdfPreferences();
        if (sdfPrefRes.contains("preferences"))
        {
            cachedSdfPrefs.fromNode(sdfPrefRes["preferences"]);
        }

        if (!cachedIsAttachedChild)
        {
            if (!raycastRenderer)
            {
                raycastRenderer = std::make_unique<CADacomb::Render::SdfRaycastRenderer>(renderer.getDevice());
            }

            std::string error;
            if (!raycastRenderer->setSdf(resolvedSdf, error) && !error.empty())
            {
                std::cerr << "SdfAssetRenderer shader error: " << error << std::endl;
            }
        }

        lastStateRevision = currentRevision;
    }

    if (cachedIsAttachedChild || !raycastRenderer || !raycastRenderer->isReady())
    {
        return;
    }

    glm::vec3 baseColor(0.72f, 0.78f, 0.86f);
    raycastRenderer->render(renderer.getColor(),
                            renderer.getNormal(),
                            renderer.getDepth(),
                            sceneData,
                            cachedBounds,
                            asset->getWorldTransform(),
                            baseColor,
                            static_cast<uint32_t>(cachedSdfPrefs.getMaxSteps()),
                            static_cast<float>(cachedSdfPrefs.getHitEpsilon()),
                            static_cast<float>(cachedSdfPrefs.getStepScale()),
                            static_cast<float>(cachedSdfPrefs.getNormalEpsilon()),
                            static_cast<float>(cachedSdfPrefs.getAmbientStrength()));
}
