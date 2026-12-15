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
        asset = std::move(sdfAsset);
        lastFormulaName.clear();
        lastFormulaHelper.clear();
        lastFormulaExpression.clear();
        lastBindingSignature.clear();
        dirty = true;
    }
}

void SdfAssetRenderer::render(Renderer& renderer, GatedDatabase& gatedDatabase, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!asset)
    {
        return;
    }

    if (!raycastRenderer)
    {
        raycastRenderer = std::make_unique<CADacomb::Render::SdfRaycastRenderer>(renderer.getDevice());
        dirty           = true;
    }

    CADacomb::FormulaBindings bindings;
    Polyglot::Node            bindingsRes = gatedDatabase.execute({
      {      "type",          "GetSdfBindings" },
      {   "version",                         1 },
      { "assetGuid", asset->getId().toString() }
    });
    if (bindingsRes.contains("type") && bindingsRes["type"].asString() == "GetSdfBindings")
    {
        for (const Polyglot::Node& numNode : bindingsRes["numbers"].asArray())
        {
            bindings.addNumber(numNode["name"].asString(), numNode["value"].asDouble());
        }
        for (const Polyglot::Node& gradNode : bindingsRes["gradients"].asArray())
        {
            std::vector<float> samples;
            const auto&        samplesArr = gradNode["samples"].asArray();
            samples.reserve(samplesArr.size());
            for (const Polyglot::Node& s : samplesArr)
            {
                samples.push_back(static_cast<float>(s.asDouble()));
            }
            bindings.addGradientSamples(gradNode["name"].asString(), samples);
        }
    }

    const CADacomb::Formula& formula          = asset->getFormula();
    std::string              bindingSignature = bindings.getSignatureKey();
    bool                     formulaChanged   = (formula.getName() != lastFormulaName) || (formula.getHelper() != lastFormulaHelper) || (formula.getExpression() != lastFormulaExpression);
    bool                     signatureChanged = (bindingSignature != lastBindingSignature);

    if (dirty || formulaChanged || signatureChanged)
    {
        std::string error;
        if (!raycastRenderer->setSdf(asset->getSdf(), bindings, error) && !error.empty())
        {
            std::cerr << "SdfAssetRenderer shader error: " << error << std::endl;
        }
        lastFormulaName       = formula.getName();
        lastFormulaHelper     = formula.getHelper();
        lastFormulaExpression = formula.getExpression();
        lastBindingSignature  = bindingSignature;
        dirty                 = false;
    }
    else
    {
        raycastRenderer->updateBindings(bindings);
    }

    if (!raycastRenderer->isReady())
    {
        return;
    }

    Polyglot::Node sdfPrefRes = gatedDatabase.execute({
      {    "type", "GetSdfPreferences" },
      { "version",                   1 }
    });
    SdfPreferences sdfPrefs;
    if (sdfPrefRes.contains("preferences"))
    {
        sdfPrefs.fromNode(sdfPrefRes["preferences"]);
    }

    glm::vec3 baseColor(0.72f, 0.78f, 0.86f);
    raycastRenderer->render(renderer.getColor(),
                            renderer.getNormal(),
                            renderer.getDepth(),
                            sceneData,
                            asset->getAABB(),
                            asset->getWorldTransform(),
                            baseColor,
                            static_cast<uint32_t>(sdfPrefs.getMaxSteps()),
                            static_cast<float>(sdfPrefs.getHitEpsilon()),
                            static_cast<float>(sdfPrefs.getStepScale()),
                            static_cast<float>(sdfPrefs.getNormalEpsilon()),
                            static_cast<float>(sdfPrefs.getAmbientStrength()));
}
