#include "Windows/ProjectExplorer/Cards/Resource/TriangulationSkinningAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/ProjectExplorer/CardTextFormatter.h"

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

    size_t vertCount = res.value("vertexCount", static_cast<size_t>(0));
    size_t boneCount = res.value("boneCount", static_cast<size_t>(0));
    ImGui::TextDisabled("for %s verts | %zu %s", CardTextFormatter::formatCount(vertCount).c_str(), boneCount, boneCount == 1 ? "bone" : "bones");
}
