#include "Windows/ProjectExplorer/Cards/Joint/JointBreakAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointBreakEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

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
    nlohmann::json res = getGatedDatabase()
                           .execute({
                             {    "type",    "GetJointBreak" },
                             { "version",                  1 },
                             {   "asset", getId().toString() }
    })
                           .toJson();
    if (res.value("type", std::string()) != "GetJointBreak")
    {
        return;
    }

    bool   enabled   = res.value("enabled", true);
    double maxForce  = res.value("maxForce", 0.0);
    double maxTorque = res.value("maxTorque", 0.0);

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
