#include "Windows/ProjectExplorer/PortContextMenu.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointBreakEditWindow.h"
#include "Windows/Asset/Joint/JointEditWindow.h"
#include "Windows/Asset/Joint/JointLimitEditWindow.h"
#include "Windows/Asset/Joint/JointMotorEditWindow.h"
#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Asset/SoftBodyEditWindow.h"
#include "Windows/Asset/TextNoteEditWindow.h"
#include "Windows/Geometry/CalculateConnectedComponentsWindow.h"
#include "Windows/Geometry/ClusterByNormalWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

PortContextMenu::PortContextMenu() {}

PortContextMenu::~PortContextMenu() {}

bool PortContextMenu::hasItems(const std::string& portType, const std::string&) const
{
    return portType == "Physics" || portType == "FaceValues" || portType == "Base" || portType == "JointLimit" || portType == "JointMotor" || portType == "JointBreak";
}

void PortContextMenu::render(GatedDatabase& gatedDatabase, Windows& windows, const CADacomb::GUID& nodeId, const std::string& assetType, const std::string& portType) const
{
    if (portType == "Physics")
    {
        if (ImGui::MenuItem("Add RigidBody..."))
        {
            nlohmann::json result = gatedDatabase
                                      .execute({
                                        {     "type", "CreateRigidBody" },
                                        {  "version",                 1 },
                                        {     "name",       "RigidBody" },
                                        { "isStatic",             false },
                                        {   "target", nodeId.toString() }
            })
                                      .toJson();
            if (result.at("type").get<std::string>() == "CreateRigidBody")
            {
                windows.open("RigidBodyEdit");
                auto editWindow = std::dynamic_pointer_cast<RigidBodyEditWindow>(windows.get("RigidBodyEdit"));
                if (editWindow)
                {
                    editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
                }
            }
        }

        if (assetType == "Triangulation" && ImGui::MenuItem("Add SoftBody..."))
        {
            nlohmann::json result = gatedDatabase
                                      .execute({
                                        {               "type",  "CreateSoftBody" },
                                        {            "version",                 1 },
                                        {               "name",        "SoftBody" },
                                        {               "mode",      "Volumetric" },
                                        {               "mass",               1.0 },
                                        {           "pressure",            2000.0 },
                                        {     "edgeCompliance",            0.0001 },
                                        {     "bendCompliance",             0.001 },
                                        {   "volumeCompliance",            0.0002 },
                                        { "internalResolution",                 5 },
                                        {            "damping",              0.25 },
                                        {           "friction",               0.4 },
                                        {        "restitution",               0.0 },
                                        {   "solverIterations",                12 },
                                        {             "target", nodeId.toString() }
            })
                                      .toJson();
            if (result.at("type").get<std::string>() == "CreateSoftBody")
            {
                windows.open("SoftBodyEdit");
                auto editWindow = std::dynamic_pointer_cast<SoftBodyEditWindow>(windows.get("SoftBodyEdit"));
                if (editWindow)
                {
                    editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
                }
            }
        }
    }
    else if (portType == "FaceValues")
    {
        if (ImGui::MenuItem("Calculate Connected Components..."))
        {
            windows.open("CalculateConnectedComponents");
            auto window = std::dynamic_pointer_cast<CalculateConnectedComponentsWindow>(windows.get("CalculateConnectedComponents"));
            if (window)
            {
                window->setTargetAsset(nodeId);
            }
        }

        if (ImGui::MenuItem("Cluster by Normal..."))
        {
            windows.open("ClusterByNormal");
            auto window = std::dynamic_pointer_cast<ClusterByNormalWindow>(windows.get("ClusterByNormal"));
            if (window)
            {
                window->setTargetAsset(nodeId);
            }
        }
    }
    else if (portType == "Base")
    {
        if (ImGui::MenuItem("Add Node"))
        {
            gatedDatabase.execute({
              {    "type",      "CreateNode" },
              { "version",                 1 },
              {    "name",            "Node" },
              {  "parent", nodeId.toString() }
            });
        }

        if (ImGui::MenuItem("Add Note..."))
        {
            nlohmann::json result = gatedDatabase
                                      .execute({
                                        {    "type",  "CreateTextNote" },
                                        { "version",                 1 },
                                        {    "name",            "Note" },
                                        {    "text",                "" },
                                        {  "parent", nodeId.toString() }
            })
                                      .toJson();
            if (result.at("type").get<std::string>() == "CreateTextNote")
            {
                windows.open("TextNoteEdit");
                auto editWindow = std::dynamic_pointer_cast<TextNoteEditWindow>(windows.get("TextNoteEdit"));
                if (editWindow)
                {
                    editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
                }
            }
        }

        if (ImGui::MenuItem("Add Joint..."))
        {
            nlohmann::json result = gatedDatabase
                                      .execute({
                                        {      "type",     "CreateJoint" },
                                        {   "version",                 1 },
                                        {      "name",           "Joint" },
                                        {    "preset",           "Hinge" },
                                        { "swingType",         "Pyramid" },
                                        {    "parent", nodeId.toString() }
            })
                                      .toJson();
            if (result.at("type").get<std::string>() == "CreateJoint")
            {
                windows.open("JointEdit");
                auto editWindow = std::dynamic_pointer_cast<JointEditWindow>(windows.get("JointEdit"));
                if (editWindow)
                {
                    editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
                }
            }
        }
    }
    else if (portType == "JointLimit")
    {
        if (ImGui::MenuItem("Add Joint Limit..."))
        {
            nlohmann::json result = gatedDatabase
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
                                        {        "target",  nodeId.toString() }
            })
                                      .toJson();
            if (result.at("type").get<std::string>() == "CreateJointLimit")
            {
                windows.open("JointLimitEdit");
                auto editWindow = std::dynamic_pointer_cast<JointLimitEditWindow>(windows.get("JointLimitEdit"));
                if (editWindow)
                {
                    editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
                }
            }
        }
    }
    else if (portType == "JointMotor")
    {
        if (ImGui::MenuItem("Add Joint Motor..."))
        {
            nlohmann::json result = gatedDatabase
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
                                        {         "target",  nodeId.toString() }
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
    else if (portType == "JointBreak")
    {
        if (ImGui::MenuItem("Add Joint Break..."))
        {
            nlohmann::json result =
              gatedDatabase
                .execute({
                  {      "type", "CreateJointBreak" },
                  {   "version",                  1 },
                  {      "name",       "JointBreak" },
                  {   "enabled",               true },
                  {  "maxForce",              500.0 },
                  { "maxTorque",              100.0 },
                  {    "target",  nodeId.toString() }
            })
                .toJson();
            if (result.at("type").get<std::string>() == "CreateJointBreak")
            {
                windows.open("JointBreakEdit");
                auto editWindow = std::dynamic_pointer_cast<JointBreakEditWindow>(windows.get("JointBreakEdit"));
                if (editWindow)
                {
                    editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
                }
            }
        }
    }
}
