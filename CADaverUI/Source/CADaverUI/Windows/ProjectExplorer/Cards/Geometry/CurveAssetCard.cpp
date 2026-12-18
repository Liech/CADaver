#include "Windows/ProjectExplorer/Cards/Geometry/CurveAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Snapshot/ProjectSnapshot.h"

#include <cstdio>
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
    std::optional<AssetSnapshot> assetSnap = getSnapshot().findAsset(getId());
    if (!assetSnap.has_value())
    {
        return;
    }

    size_t currentRevision = assetSnap->getRevision();
    if (!hasCache || currentRevision != cachedRevision)
    {
        cachedRevision = currentRevision;
        cachedSummary.clear();

        Polyglot::Node res = getGatedDatabase().execute({
          {      "type",    "GetCurveAsset" },
          {   "version",                  1 },
          { "assetGuid", getId().toString() }
        });
        if (res.contains("type") && res["type"].asString() == "GetCurveAsset")
        {
            std::string kind   = res.contains("curveKind") ? res["curveKind"].asString() : std::string("Curve");
            size_t      pts    = (res.contains("controlPoints") && res["controlPoints"].isArray()) ? res["controlPoints"].asArray().size() : 0;
            bool        closed = res.contains("closed") ? res["closed"].asBool() : false;
            char        buf[96];
            if (closed)
            {
                std::snprintf(buf, sizeof(buf), "%s | %zu pts | closed", kind.c_str(), pts);
            }
            else
            {
                std::snprintf(buf, sizeof(buf), "%s | %zu pts", kind.c_str(), pts);
            }
            cachedSummary = buf;
        }
        hasCache = true;
    }

    if (!cachedSummary.empty())
    {
        ImGui::TextDisabled("%s", cachedSummary.c_str());
    }
}
