#include "Windows/ProjectExplorer/Cards/Joint/JointAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/Joint/JointAsset.h"
#include "Windows/Asset/Joint/JointEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

JointAssetCard::JointAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

JointAssetCard::~JointAssetCard() {}

void JointAssetCard::renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Joint..."))
    {
        windows.open("JointEdit");
        if (auto editWindow = std::dynamic_pointer_cast<JointEditWindow>(windows.get("JointEdit")))
        {
            editWindow->setTarget(getId());
        }
    }

    if (ImGui::MenuItem("Add Joint Limit"))
    {
        windows.enqueue({
          {          "type",                  "CreateJointLimit" },
          {       "version",                                   1 },
          {     "assetGuid", CADacomb::GUID::random().toString() },
          {          "name",                        "JointLimit" },
          {          "axis",                          "AngularZ" },
          {      "hardMode",                           "Limited" },
          {       "hardMin",                                -1.0 },
          {       "hardMax",                                 1.0 },
          {   "softEnabled",                               false },
          {       "softMin",                                -0.5 },
          {       "softMax",                                 0.5 },
          { "softStiffness",                                20.0 },
          {   "softDamping",                                 2.0 },
          {      "friction",                                 0.0 },
          {        "target",                  getId().toString() }
        });
    }

    if (ImGui::MenuItem("Add Joint Motor"))
    {
        windows.enqueue({
          {           "type",                  "CreateJointMotor" },
          {        "version",                                   1 },
          {      "assetGuid", CADacomb::GUID::random().toString() },
          {           "name",                        "JointMotor" },
          {           "axis",                          "AngularZ" },
          {           "mode",                          "Position" },
          { "targetPosition",                                 0.0 },
          { "targetVelocity",                                 0.0 },
          {      "stiffness",                               100.0 },
          {        "damping",                                10.0 },
          {       "maxForce",                              1000.0 },
          {         "target",                  getId().toString() }
        });
    }

    if (ImGui::MenuItem("Add Joint Break"))
    {
        windows.enqueue({
          {      "type",                  "CreateJointBreak" },
          {   "version",                                   1 },
          { "assetGuid", CADacomb::GUID::random().toString() },
          {      "name",                        "JointBreak" },
          {   "enabled",                                true },
          {  "maxForce",                               500.0 },
          { "maxTorque",                               100.0 },
          {    "target",                  getId().toString() }
        });
    }

    ImGui::Separator();
}

void JointAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("JointEdit");
    if (auto editWindow = std::dynamic_pointer_cast<JointEditWindow>(windows.get("JointEdit")))
    {
        editWindow->setTarget(getId());
    }
}

std::string JointAssetCard::getIcon() const
{
    return "Default";
}

void JointAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* joint = dynamic_cast<const JointAsset*>(readView.tryGetAsset(getId()));
    if (!joint)
    {
        return;
    }

    bool        enabled   = joint->isEnabled();
    std::string preset    = CADacomb::Physics::toString(joint->getPreset());
    std::string swingType = CADacomb::Physics::toString(joint->getSwingType());

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2.0f, 1.0f));
    std::string checkboxLabel = "Enabled##JointEnabled_" + getId().toString();
    if (ImGui::Checkbox(checkboxLabel.c_str(), &enabled))
    {
        enqueueCardCommand({
          {      "type",      "UpdateJoint" },
          {   "version",                  1 },
          {     "asset", getId().toString() },
          {    "preset",             preset },
          { "swingType",          swingType },
          {   "enabled",            enabled }
        });
    }
    ImGui::PopStyleVar();

    if (!preset.empty())
    {
        ImGui::SameLine();
        ImGui::TextDisabled("| %s", preset.c_str());
    }
}
