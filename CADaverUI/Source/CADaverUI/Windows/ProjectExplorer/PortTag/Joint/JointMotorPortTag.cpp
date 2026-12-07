#include "Windows/ProjectExplorer/PortTag/Joint/JointMotorPortTag.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointMotorEditWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

JointMotorPortTag::JointMotorPortTag()
  : LinkPortTag("JointMotor", "Links a motorized actuator configuration to this joint.")
{
}

JointMotorPortTag::~JointMotorPortTag() {}

bool JointMotorPortTag::hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)node;
    (void)port;
    return true;
}

void JointMotorPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)port;
    if (ImGui::MenuItem("Add Joint Motor..."))
    {
        nlohmann::json result = gatedDatabase
                                  .execute({
                                    {           "type",        "CreateJointMotor" },
                                    {        "version",                         1 },
                                    {           "name",              "JointMotor" },
                                    {           "axis",                "AngularZ" },
                                    {           "mode",                "Position" },
                                    { "targetPosition",                       0.0 },
                                    { "targetVelocity",                       0.0 },
                                    {      "stiffness",                     100.0 },
                                    {        "damping",                      10.0 },
                                    {       "maxForce",                    1000.0 },
                                    {         "target", node.getNode().toString() }
        })
                                  .toJson();
        if (result.at("type").get<std::string>() == "CreateJointMotor")
        {
            windows.open("JointMotorEdit");
            auto editWindow = std::dynamic_pointer_cast<JointMotorEditWindow>(windows.get("JointMotorEdit"));
            if (editWindow)
            {
                editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
            }
        }
    }
}
