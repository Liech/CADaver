#include "Windows/ProjectExplorer/Cards/Resource/TriangulationSkinningAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"

#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include <cstdio>

#include <imgui.h>
#include <nlohmann/json.hpp>

TriangulationSkinningAssetCard::TriangulationSkinningAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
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

void TriangulationSkinningAssetCard::renderCustomBody()
{
    std::optional<AssetSnapshot> assetSnap = getSnapshot().findAsset(getId());
    if (!assetSnap.has_value())
    {
        return;
    }

    AssetDetailQuery details = assetSnap->getDetails();
    if (!details.isSuccess())
    {
        return;
    }

    const Polyglot::Node& data      = details.getData();
    size_t                vertCount = data.contains("vertexCount") ? data["vertexCount"].asSize() : 0;
    size_t                boneCount = data.contains("boneCount") ? data["boneCount"].asSize() : 0;
    ImGui::TextDisabled("for %s verts | %zu %s", CardTextFormatter::formatCount(vertCount).c_str(), boneCount, boneCount == 1 ? "bone" : "bones");
}
