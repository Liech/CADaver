#include "Windows/ProjectExplorer/Cards/Resource/UVAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/ProjectExplorer/CardTextFormatter.h"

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

    size_t triCount = res.value("triangleCount", static_cast<size_t>(0));
    ImGui::TextDisabled("for %s tris", CardTextFormatter::formatCount(triCount).c_str());
}
