#include "Windows/ProjectExplorer/Cards/Joint/JointAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Asset/Joint/JointBreakEditWindow.h"
#include "Windows/Asset/Joint/JointEditWindow.h"
#include "Windows/Asset/Joint/JointLimitEditWindow.h"
#include "Windows/Asset/Joint/JointMotorEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

JointAssetCard::JointAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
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

    if (ImGui::MenuItem("Add Joint Limit..."))
    {
        nlohmann::json res = gatedDatabase
                               .execute({
                                 {          "type", "CreateJointLimit" },
                                 {       "version",                  1 },
                                 {          "name",       "JointLimit" },
                                 {          "axis",         "AngularZ" },
                                 {      "hardMode",          "Limited" },
                                 {       "hardMin",               -1.0 },
                                 {       "hardMax",                1.0 },
                                 {   "softEnabled",              false },
                                 {       "softMin",               -0.5 },
                                 {       "softMax",                0.5 },
                                 { "softStiffness",               20.0 },
                                 {   "softDamping",                2.0 },
                                 {      "friction",                0.0 },
                                 {        "target", getId().toString() }
        })
                               .toJson();
        if (res.at("type").get<std::string>() == "CreateJointLimit")
        {
            windows.open("JointLimitEdit");
            if (auto w = std::dynamic_pointer_cast<JointLimitEditWindow>(windows.get("JointLimitEdit")))
            {
                w->setTarget(CADacomb::GUID(res.at("asset").get<std::string>()));
            }
        }
    }

    if (ImGui::MenuItem("Add Joint Motor..."))
    {
        nlohmann::json res = gatedDatabase
                               .execute({
                                 {           "type", "CreateJointMotor" },
                                 {        "version",                  1 },
                                 {           "name",       "JointMotor" },
                                 {           "axis",         "AngularZ" },
                                 {           "mode",         "Position" },
                                 { "targetPosition",                0.0 },
                                 { "targetVelocity",                0.0 },
                                 {      "stiffness",              100.0 },
                                 {        "damping",               10.0 },
                                 {       "maxForce",             1000.0 },
                                 {         "target", getId().toString() }
        })
                               .toJson();
        if (res.at("type").get<std::string>() == "CreateJointMotor")
        {
            windows.open("JointMotorEdit");
            if (auto w = std::dynamic_pointer_cast<JointMotorEditWindow>(windows.get("JointMotorEdit")))
            {
                w->setTarget(CADacomb::GUID(res.at("asset").get<std::string>()));
            }
        }
    }

    if (ImGui::MenuItem("Add Joint Break..."))
    {
        nlohmann::json res =
          gatedDatabase
            .execute({
              {      "type", "CreateJointBreak" },
              {   "version",                  1 },
              {      "name",       "JointBreak" },
              {   "enabled",               true },
              {  "maxForce",              500.0 },
              { "maxTorque",              100.0 },
              {    "target", getId().toString() }
        })
            .toJson();
        if (res.at("type").get<std::string>() == "CreateJointBreak")
        {
            windows.open("JointBreakEdit");
            if (auto w = std::dynamic_pointer_cast<JointBreakEditWindow>(windows.get("JointBreakEdit")))
            {
                w->setTarget(CADacomb::GUID(res.at("asset").get<std::string>()));
            }
        }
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

void JointAssetCard::renderCustomBody()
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
    std::string           preset    = data.contains("preset") ? data["preset"].asString() : std::string();
    std::string           swingType = data.contains("swingType") ? data["swingType"].asString() : std::string();

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2.0f, 1.0f));
    std::string checkboxLabel = "Enabled##JointEnabled_" + getId().toString();
    if (ImGui::Checkbox(checkboxLabel.c_str(), &enabled))
    {
        getGatedDatabase().execute({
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
