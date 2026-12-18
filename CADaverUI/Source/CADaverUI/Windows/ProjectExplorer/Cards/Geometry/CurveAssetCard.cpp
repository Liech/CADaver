#include "Windows/ProjectExplorer/Cards/Geometry/CurveAssetCard.h"

#include "Execution/GatedDatabase.h"

#include <imgui.h>
#include <nlohmann/json.hpp>

CurveAssetCard::CurveAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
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
    Polyglot::Node res = getGatedDatabase().execute({
      {      "type",    "GetCurveAsset" },
      {   "version",                  1 },
      { "assetGuid", getId().toString() }
    });
    if (!res.contains("type") || res["type"].asString() != "GetCurveAsset")
    {
        return;
    }

    std::string kind   = res.contains("curveKind") ? res["curveKind"].asString() : std::string("Curve");
    size_t      pts    = (res.contains("controlPoints") && res["controlPoints"].isArray()) ? res["controlPoints"].asArray().size() : 0;
    bool        closed = res.contains("closed") ? res["closed"].asBool() : false;
    if (closed)
    {
        ImGui::TextDisabled("%s | %zu pts | closed", kind.c_str(), pts);
    }
    else
    {
        ImGui::TextDisabled("%s | %zu pts", kind.c_str(), pts);
    }
}
