#include "Windows/ProjectExplorer/Cards/Resource/UVAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"

#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include <cstdio>

#include <imgui.h>
#include <nlohmann/json.hpp>

UVAssetCard::UVAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

UVAssetCard::~UVAssetCard() {}

void UVAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string UVAssetCard::getIcon() const
{
    return "UVResource";
}

void UVAssetCard::renderCustomBody()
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

    const Polyglot::Node& data     = details.getData();
    size_t                triCount = data.contains("triangleCount") ? data["triangleCount"].asSize() : 0;
    ImGui::TextDisabled("for %s tris", CardTextFormatter::formatCount(triCount).c_str());
}
