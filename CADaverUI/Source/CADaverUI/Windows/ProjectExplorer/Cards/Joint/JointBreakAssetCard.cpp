#include "Windows/ProjectExplorer/Cards/Joint/JointBreakAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/Joint/JointBreakResource.h"
#include "Windows/Asset/Joint/JointBreakEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

JointBreakAssetCard::JointBreakAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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

void JointBreakAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* res = dynamic_cast<const JointBreakResource*>(readView.tryGetAsset(getId()));
    if (!res)
    {
        return;
    }

    bool   enabled   = res->getBreakConfig().isEnabled();
    double maxForce  = res->getBreakConfig().getMaxForce();
    double maxTorque = res->getBreakConfig().getMaxTorque();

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
