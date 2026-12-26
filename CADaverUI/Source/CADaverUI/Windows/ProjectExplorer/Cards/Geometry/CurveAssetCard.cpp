#include "Windows/ProjectExplorer/Cards/Geometry/CurveAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"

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

    AssetDetailQuery details = assetSnap->getDetails();
    if (!details.isSuccess())
    {
        return;
    }

    const Polyglot::Node& data   = details.getData();
    std::string           kind   = data.contains("curveKind") ? data["curveKind"].asString() : std::string("Curve");
    size_t                pts    = data.contains("controlPointCount") ? data["controlPointCount"].asSize() : 0;
    bool                  closed = data.contains("closed") ? data["closed"].asBool() : false;
    if (closed)
    {
        ImGui::TextDisabled("%s | %zu pts | closed", kind.c_str(), pts);
    }
    else
    {
        ImGui::TextDisabled("%s | %zu pts", kind.c_str(), pts);
    }
}
