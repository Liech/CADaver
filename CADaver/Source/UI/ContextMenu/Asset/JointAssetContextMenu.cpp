#include "UI/ContextMenu/Asset/JointAssetContextMenu.h"

#include "Core/Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointBreakEditWindow.h"
#include "Windows/Asset/Joint/JointEditWindow.h"
#include "Windows/Asset/Joint/JointLimitEditWindow.h"
#include "Windows/Asset/Joint/JointMotorEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

JointAssetContextMenu::JointAssetContextMenu() {}

JointAssetContextMenu::~JointAssetContextMenu() {}

void JointAssetContextMenu::render(GatedDatabase& gatedDatabase, Windows& windows, const CADacomb::GUID& assetGuid)
{
    if (ImGui::MenuItem("Edit Joint..."))
    {
        windows.open("JointEdit");
        if (auto w = std::dynamic_pointer_cast<JointEditWindow>(windows.get("JointEdit")))
        {
            w->setTarget(assetGuid);
        }
    }

    if (ImGui::MenuItem("Add Joint Limit..."))
    {
        nlohmann::json res = gatedDatabase
                               .execute({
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
                                 {        "target",                assetGuid.toString() }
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
                                 {         "target",                assetGuid.toString() }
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
        nlohmann::json res = gatedDatabase
                               .execute({
                                 {      "type",                  "CreateJointBreak" },
                                 {   "version",                                   1 },
                                 { "assetGuid", CADacomb::GUID::random().toString() },
                                 {      "name",                        "JointBreak" },
                                 {   "enabled",                                true },
                                 {  "maxForce",                               500.0 },
                                 { "maxTorque",                               100.0 },
                                 {    "target",                assetGuid.toString() }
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
}
