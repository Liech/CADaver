#include "Windows/ProjectExplorer/Cards/Resource/SoftBodyAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/SoftBodyEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

SoftBodyAssetCard::SoftBodyAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

SoftBodyAssetCard::~SoftBodyAssetCard() {}

void SoftBodyAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit SoftBody..."))
    {
        windows.open("SoftBodyEdit");
        auto editWindow = std::dynamic_pointer_cast<SoftBodyEditWindow>(windows.get("SoftBodyEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }

    ImGui::Separator();
}

void SoftBodyAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("SoftBodyEdit");
    auto editWindow = std::dynamic_pointer_cast<SoftBodyEditWindow>(windows.get("SoftBodyEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string SoftBodyAssetCard::getIcon() const
{
    return "SoftBodyResource";
}

bool SoftBodyAssetCard::canHide() const
{
    return false;
}

void SoftBodyAssetCard::renderCustomBody()
{
    nlohmann::json res = getGatedDatabase()
                           .execute({
                             {    "type",      "GetSoftBody" },
                             { "version",                  1 },
                             {   "asset", getId().toString() }
    })
                           .toJson();
    if (res.value("type", std::string()) != "GetSoftBody")
    {
        return;
    }

    std::string mode = res.value("mode", std::string());
    double      mass = res.value("mass", 0.0);
    ImGui::TextDisabled("%s | %.3g kg", mode.c_str(), mass);
}
