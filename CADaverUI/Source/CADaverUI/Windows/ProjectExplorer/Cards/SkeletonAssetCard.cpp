#include "Windows/ProjectExplorer/Cards/SkeletonAssetCard.h"

#include "Execution/GatedDatabase.h"

#include <imgui.h>
#include <nlohmann/json.hpp>

SkeletonAssetCard::SkeletonAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

SkeletonAssetCard::~SkeletonAssetCard() {}

void SkeletonAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string SkeletonAssetCard::getIcon() const
{
    return "Skeleton";
}

void SkeletonAssetCard::renderCustomBody()
{
    nlohmann::json res = getGatedDatabase()
                           .execute({
                             {      "type",     "GetAssetInfo" },
                             {   "version",                  1 },
                             { "assetGuid", getId().toString() }
    })
                           .toJson();
    if (res.value("type", std::string()) != "GetAssetInfo")
    {
        return;
    }

    size_t boneCount = res.value("boneCount", static_cast<size_t>(0));
    ImGui::TextDisabled("%zu %s", boneCount, boneCount == 1 ? "bone" : "bones");
}
