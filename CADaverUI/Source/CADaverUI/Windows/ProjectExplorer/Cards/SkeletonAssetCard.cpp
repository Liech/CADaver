#include "Windows/ProjectExplorer/Cards/SkeletonAssetCard.h"

#include "Execution/GatedDatabase.h"

#include <imgui.h>
#include <nlohmann/json.hpp>

SkeletonAssetCard::SkeletonAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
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
    Polyglot::Node res = getGatedDatabase().execute({
      {      "type",     "GetAssetInfo" },
      {   "version",                  1 },
      { "assetGuid", getId().toString() }
    });
    if (!res.contains("type") || res["type"].asString() != "GetAssetInfo")
    {
        return;
    }

    size_t boneCount = res.contains("boneCount") ? res["boneCount"].asSize() : 0;
    ImGui::TextDisabled("%zu %s", boneCount, boneCount == 1 ? "bone" : "bones");
}
