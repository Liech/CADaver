#include "Windows/ProjectExplorer/Cards/Joint/JointMotorAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Asset/Joint/JointMotorEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

JointMotorAssetCard::JointMotorAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

JointMotorAssetCard::~JointMotorAssetCard() {}

void JointMotorAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Joint Motor..."))
    {
        windows.open("JointMotorEdit");
        if (auto w = std::dynamic_pointer_cast<JointMotorEditWindow>(windows.get("JointMotorEdit")))
        {
            w->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void JointMotorAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("JointMotorEdit");
    if (auto w = std::dynamic_pointer_cast<JointMotorEditWindow>(windows.get("JointMotorEdit")))
    {
        w->setTarget(getId());
    }
}

std::string JointMotorAssetCard::getIcon() const
{
    return "JointMotor";
}

bool JointMotorAssetCard::canHide() const
{
    return false;
}

void JointMotorAssetCard::renderCustomBody()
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

    const Polyglot::Node& data = details.getData();
    std::string           axis = data.contains("axis") ? data["axis"].asString() : std::string();
    std::string           mode = data.contains("mode") ? data["mode"].asString() : std::string();
    if (mode == "Position")
    {
        double target = data.contains("targetPosition") ? data["targetPosition"].asDouble() : 0.0;
        ImGui::TextDisabled("%s | %s | %.3g", axis.c_str(), mode.c_str(), target);
    }
    else if (mode == "Velocity")
    {
        double target = data.contains("targetVelocity") ? data["targetVelocity"].asDouble() : 0.0;
        ImGui::TextDisabled("%s | %s | %.3g", axis.c_str(), mode.c_str(), target);
    }
    else
    {
        ImGui::TextDisabled("%s | %s", axis.c_str(), mode.c_str());
    }
}
