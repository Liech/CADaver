#include "Windows/ProjectExplorer/Cards/Geometry/CurveAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Curve/CurveAsset.h"

#include <cstdio>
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

void CurveAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* curveAsset = dynamic_cast<const CurveAsset*>(readView.tryGetAsset(getId()));
    if (!curveAsset)
    {
        return;
    }

    std::string kind   = CurveAsset::KindToString(curveAsset->getCurveKind());
    size_t      pts    = curveAsset->getControlPoints().size();
    bool        closed = curveAsset->isClosed();
    if (closed)
    {
        ImGui::TextDisabled("%s | %zu pts | closed", kind.c_str(), pts);
    }
    else
    {
        ImGui::TextDisabled("%s | %zu pts", kind.c_str(), pts);
    }
}
