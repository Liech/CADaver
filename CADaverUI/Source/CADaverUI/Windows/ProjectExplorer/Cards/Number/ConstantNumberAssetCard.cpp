#include "Windows/ProjectExplorer/Cards/Number/ConstantNumberAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/ConstantNumberEditWindow.h"
#include "Windows/Windows.h"

#include <cstdio>
#include <imgui.h>

ConstantNumberAssetCard::ConstantNumberAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

ConstantNumberAssetCard::~ConstantNumberAssetCard() {}

void ConstantNumberAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Number..."))
    {
        windows.open("ConstantNumberEdit");
        auto editWindow = std::dynamic_pointer_cast<ConstantNumberEditWindow>(windows.get("ConstantNumberEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void ConstantNumberAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("ConstantNumberEdit");
    auto editWindow = std::dynamic_pointer_cast<ConstantNumberEditWindow>(windows.get("ConstantNumberEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string ConstantNumberAssetCard::getIcon() const
{
    return "Note";
}

void ConstantNumberAssetCard::renderCustomBody()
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

    size_t rev = infoRes["revision"].asSize();
    if (!hasCache || rev != cachedRevision)
    {
        cachedRevision        = rev;
        double         val    = 0.0;
        Polyglot::Node numRes = getGatedDatabase().execute({
          {      "type", "GetConstantNumber" },
          {   "version",                   1 },
          { "assetGuid",  getId().toString() }
        });
        if (numRes.contains("type") && numRes["type"].asString() == "GetConstantNumber")
        {
            val = numRes["value"].asDouble();
        }
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Value: %.4f", val);
        cachedSummary = buf;
        hasCache      = true;
    }

    ImGui::TextDisabled("%s", cachedSummary.c_str());
}
