#include "Windows/ProjectExplorer/Cards/Resource/UVAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Triangulation/Attributes/UVResource.h"

#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include <cstdio>

#include <imgui.h>
#include <nlohmann/json.hpp>

UVAssetCard::UVAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

UVAssetCard::~UVAssetCard() {}

void UVAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string UVAssetCard::getIcon() const
{
    return "UVResource";
}

void UVAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* uvResource = dynamic_cast<const UVResource*>(readView.tryGetAsset(getId()));
    if (!uvResource)
    {
        return;
    }

    size_t triCount = uvResource->getUVs().getCornerCount() / 3;
    ImGui::TextDisabled("for %s tris", CardTextFormatter::formatCount(triCount).c_str());
}
