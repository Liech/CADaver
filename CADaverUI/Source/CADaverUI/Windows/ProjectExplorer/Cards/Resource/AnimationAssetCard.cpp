#include "Windows/ProjectExplorer/Cards/Resource/AnimationAssetCard.h"

#include "Animation/AnimationResource.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"

#include <cstdio>

#include <imgui.h>
#include <nlohmann/json.hpp>

AnimationAssetCard::AnimationAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

AnimationAssetCard::~AnimationAssetCard() {}

void AnimationAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string AnimationAssetCard::getIcon() const
{
    return "AnimationResource";
}

void AnimationAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* animResource = dynamic_cast<const AnimationResource*>(readView.tryGetAsset(getId()));
    if (!animResource)
    {
        return;
    }

    size_t trackCount = animResource->getClip().getTracks().size();
    double duration   = animResource->getClip().getDuration();
    ImGui::TextDisabled("for %zu %s | %.2g s", trackCount, trackCount == 1 ? "bone" : "bones", duration);
}
