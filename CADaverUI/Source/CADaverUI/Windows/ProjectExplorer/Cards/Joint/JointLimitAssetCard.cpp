#include "Windows/ProjectExplorer/Cards/Joint/JointLimitAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/Joint/JointLimitResource.h"
#include "Windows/Asset/Joint/JointLimitEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

JointLimitAssetCard::JointLimitAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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

void JointLimitAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* res = dynamic_cast<const JointLimitResource*>(readView.tryGetAsset(getId()));
    if (!res)
    {
        return;
    }

    std::string axis     = CADacomb::Physics::toString(res->getAxis());
    std::string hardMode = CADacomb::Physics::toString(res->getHardLimit().getMode());
    if (hardMode == "Limited")
    {
        ImGui::TextDisabled("%s | [%.3g, %.3g]", axis.c_str(), res->getHardLimit().getMin(), res->getHardLimit().getMax());
    }
    else
    {
        ImGui::TextDisabled("%s | %s", axis.c_str(), hardMode.c_str());
    }
}
