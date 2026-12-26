#include "Windows/ProjectExplorer/Cards/Joint/JointBreakAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Asset/Joint/JointBreakEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

JointBreakAssetCard::JointBreakAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

JointBreakAssetCard::~JointBreakAssetCard() {}

void JointBreakAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Joint Break..."))
    {
        windows.open("JointBreakEdit");
        if (auto w = std::dynamic_pointer_cast<JointBreakEditWindow>(windows.get("JointBreakEdit")))
        {
            w->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void JointBreakAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("JointBreakEdit");
    if (auto w = std::dynamic_pointer_cast<JointBreakEditWindow>(windows.get("JointBreakEdit")))
    {
        w->setTarget(getId());
    }
}

std::string JointBreakAssetCard::getIcon() const
{
    return "JointBreak";
}

bool JointBreakAssetCard::canHide() const
{
    return false;
}

void JointBreakAssetCard::renderCustomBody()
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

    const Polyglot::Node& data      = details.getData();
    bool                  enabled   = data.contains("enabled") ? data["enabled"].asBool() : true;
    double                maxForce  = data.contains("maxForce") ? data["maxForce"].asDouble() : 0.0;
    double                maxTorque = data.contains("maxTorque") ? data["maxTorque"].asDouble() : 0.0;

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2.0f, 1.0f));
    std::string checkboxLabel = "Enabled##JointBreakEnabled_" + getId().toString();
    if (ImGui::Checkbox(checkboxLabel.c_str(), &enabled))
    {
        getGatedDatabase().execute({
          {      "type", "UpdateJointBreak" },
          {   "version",                  1 },
          {     "asset", getId().toString() },
          {   "enabled",            enabled },
          {  "maxForce",           maxForce },
          { "maxTorque",          maxTorque }
        });
    }
    ImGui::PopStyleVar();

    ImGui::SameLine();
    ImGui::TextDisabled("| %.4g N / %.4g Nm", maxForce, maxTorque);
}
