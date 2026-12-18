#include "Windows/ProjectExplorer/Cards/Geometry/SplitCurveAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/SplitCurveEditWindow.h"
#include "Windows/Windows.h"

#include <cstdio>
#include <imgui.h>

SplitCurveAssetCard::SplitCurveAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

SplitCurveAssetCard::~SplitCurveAssetCard() {}

void SplitCurveAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Split Curve..."))
    {
        windows.open("SplitCurveEdit");
        auto editWindow = std::dynamic_pointer_cast<SplitCurveEditWindow>(windows.get("SplitCurveEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void SplitCurveAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("SplitCurveEdit");
    auto editWindow = std::dynamic_pointer_cast<SplitCurveEditWindow>(windows.get("SplitCurveEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string SplitCurveAssetCard::getIcon() const
{
    return "Curve";
}

void SplitCurveAssetCard::renderCustomBody()
{
    Polyglot::Node infoRes = getGatedDatabase().execute({
      {      "type",     "GetAssetInfo" },
      {   "version",                  1 },
      { "assetGuid", getId().toString() }
    });
    if (!infoRes.contains("type") || infoRes["type"].asString() != "GetAssetInfo")
    {
        return;
    }

    size_t currentSignature = infoRes.contains("inputSignature") ? infoRes["inputSignature"].asSize() : infoRes["revision"].asSize();
    if (!hasCache || currentSignature != cachedSignature)
    {
        cachedSignature = currentSignature;

        std::string modeName    = infoRes.contains("modeName") ? infoRes["modeName"].asString() : "FixedCount";
        size_t      outputCount = 0;

        Polyglot::Node splitRes = getGatedDatabase().execute({
          {      "type",    "GetSplitCurve" },
          {   "version",                  1 },
          { "assetGuid", getId().toString() }
        });
        if (splitRes.contains("type") && splitRes["type"].asString() == "GetSplitCurve")
        {
            outputCount = splitRes["outputCurveCount"].asSize();
        }

        char buf[96];
        if (modeName == "Distance")
        {
            double dist = infoRes.contains("distance") ? infoRes["distance"].asDouble() : 1.0;
            std::snprintf(buf, sizeof(buf), "Distance (%.2f)  |  %zu curves", dist, outputCount);
        }
        else
        {
            size_t cnt = infoRes.contains("count") ? infoRes["count"].asSize() : 0;
            std::snprintf(buf, sizeof(buf), "Count (%zu)  |  %zu curves", cnt, outputCount);
        }
        cachedSummary = buf;
        hasCache      = true;
    }

    ImGui::TextDisabled("%s", cachedSummary.c_str());
}
