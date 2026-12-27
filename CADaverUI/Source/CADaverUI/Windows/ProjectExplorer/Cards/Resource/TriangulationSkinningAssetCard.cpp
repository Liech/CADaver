#include "Windows/ProjectExplorer/Cards/Resource/TriangulationSkinningAssetCard.h"

#include "Animation/Skinning/TriangulationSkinningResource.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"

#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include <cstdio>

#include <imgui.h>
#include <nlohmann/json.hpp>

TriangulationSkinningAssetCard::TriangulationSkinningAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

TriangulationSkinningAssetCard::~TriangulationSkinningAssetCard() {}

void TriangulationSkinningAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string TriangulationSkinningAssetCard::getIcon() const
{
    return "TriangulationSkinningResource";
}

bool TriangulationSkinningAssetCard::canHide() const
{
    return false;
}

void TriangulationSkinningAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* skinResource = dynamic_cast<const TriangulationSkinningResource*>(readView.tryGetAsset(getId()));
    if (!skinResource)
    {
        return;
    }

    const CADacomb::Animation::TriangulationSkinning& skinning = skinResource->getSkinning();
    size_t                                            maxBone  = 0;
    bool                                              hasBone  = false;
    for (const CADacomb::Animation::VertexSkinWeights& vw : skinning.getAllVertexWeights())
    {
        const glm::uvec4& indices = vw.getJointIndices();
        const glm::dvec4& weights = vw.getWeights();
        for (int k = 0; k < 4; k++)
        {
            if (weights[k] > 0.0)
            {
                if (!hasBone || indices[k] > maxBone)
                {
                    maxBone = indices[k];
                    hasBone = true;
                }
            }
        }
    }

    size_t vertCount = skinning.getVertexCount();
    size_t boneCount = hasBone ? (maxBone + 1) : 0;
    ImGui::TextDisabled("for %s verts | %zu %s", CardTextFormatter::formatCount(vertCount).c_str(), boneCount, boneCount == 1 ? "bone" : "bones");
}
