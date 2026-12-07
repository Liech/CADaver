#include "Windows/ProjectExplorer/PortTag/PhysicsPortTag.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Asset/SoftBodyEditWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

PhysicsPortTag::PhysicsPortTag()
  : LinkPortTag("RigidBodyResource", "Links a RigidBody or SoftBody simulation resource to this asset.")
{
}

PhysicsPortTag::~PhysicsPortTag() {}

bool PhysicsPortTag::hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)node;
    (void)port;
    return true;
}

void PhysicsPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)port;
    const CADacomb::GUID& nodeId = node.getNode();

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

    if (node.getAssetType() == "Triangulation" && ImGui::MenuItem("Add SoftBody..."))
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
