#include "Windows/ProjectExplorer/Cards/Geometry/CurveAssetCard.h"

#include "Execution/GatedDatabase.h"

#include <imgui.h>
#include <nlohmann/json.hpp>

CurveAssetCard::CurveAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

CurveAssetCard::~CurveAssetCard() {}

void CurveAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string CurveAssetCard::getIcon() const
{
    return "Default";
}

void CurveAssetCard::renderCustomBody()
{
    nlohmann::json res = getGatedDatabase()
                           .execute({
                             {      "type",    "GetCurveAsset" },
                             {   "version",                  1 },
                             { "assetGuid", getId().toString() }
    })
                           .toJson();
    if (res.value("type", std::string()) != "GetCurveAsset")
    {
        return;
    }

    std::string kind   = res.value("curveKind", std::string("Curve"));
    size_t      pts    = res.contains("controlPoints") && res["controlPoints"].is_array() ? res["controlPoints"].size() : 0;
    bool        closed = res.value("closed", false);
    if (closed)
    {
        ImGui::TextDisabled("%s | %zu pts | closed", kind.c_str(), pts);
    }
    else
    {
        ImGui::TextDisabled("%s | %zu pts", kind.c_str(), pts);
    }
}
