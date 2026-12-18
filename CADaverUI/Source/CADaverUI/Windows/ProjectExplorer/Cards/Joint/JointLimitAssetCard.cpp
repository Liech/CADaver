#include "Windows/ProjectExplorer/Cards/Joint/JointLimitAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointLimitEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

JointLimitAssetCard::JointLimitAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

JointLimitAssetCard::~JointLimitAssetCard() {}

void JointLimitAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Joint Limit..."))
    {
        windows.open("JointLimitEdit");
        if (auto w = std::dynamic_pointer_cast<JointLimitEditWindow>(windows.get("JointLimitEdit")))
        {
            w->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void JointLimitAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("JointLimitEdit");
    if (auto w = std::dynamic_pointer_cast<JointLimitEditWindow>(windows.get("JointLimitEdit")))
    {
        w->setTarget(getId());
    }
}

std::string JointLimitAssetCard::getIcon() const
{
    return "JointLimit";
}

bool JointLimitAssetCard::canHide() const
{
    return false;
}

void JointLimitAssetCard::renderCustomBody()
{
    nlohmann::json res = getGatedDatabase()
                           .execute({
                             {    "type",    "GetJointLimit" },
                             { "version",                  1 },
                             {   "asset", getId().toString() }
    })
                           .toJson();
    if (res.value("type", std::string()) != "GetJointLimit")
    {
        return;
    }

    std::string axis     = res.value("axis", std::string());
    std::string hardMode = res.value("hardMode", std::string());
    if (hardMode == "Limited")
    {
        double hardMin = res.value("hardMin", 0.0);
        double hardMax = res.value("hardMax", 0.0);
        ImGui::TextDisabled("%s | [%.3g, %.3g]", axis.c_str(), hardMin, hardMax);
    }
    else
    {
        ImGui::TextDisabled("%s | %s", axis.c_str(), hardMode.c_str());
    }
}
