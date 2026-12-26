#include "Windows/ProjectExplorer/Cards/Joint/JointLimitAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Asset/Joint/JointLimitEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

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
    std::optional<AssetSnapshot> assetSnapshot = getSnapshot().findAsset(getId());
    if (!assetSnapshot.has_value())
    {
        return;
    }

    AssetDetailQuery details = assetSnapshot->getDetails();
    if (!details.isSuccess())
    {
        return;
    }

    const Polyglot::Node& data     = details.getData();
    std::string           axis     = data.contains("axis") ? data["axis"].asString() : std::string();
    std::string           hardMode = data.contains("hardMode") ? data["hardMode"].asString() : std::string();
    if (hardMode == "Limited")
    {
        double hardMin = data.contains("hardMin") ? data["hardMin"].asDouble() : 0.0;
        double hardMax = data.contains("hardMax") ? data["hardMax"].asDouble() : 0.0;
        ImGui::TextDisabled("%s | [%.3g, %.3g]", axis.c_str(), hardMin, hardMax);
    }
    else
    {
        ImGui::TextDisabled("%s | %s", axis.c_str(), hardMode.c_str());
    }
}
