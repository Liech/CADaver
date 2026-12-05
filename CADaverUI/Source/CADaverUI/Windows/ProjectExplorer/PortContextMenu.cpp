#include "Windows/ProjectExplorer/PortContextMenu.h"

#include "Execution/GatedDatabase.h"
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
    return portType == "Physics" || portType == "FaceValues" || portType == "Base";
}

void PortContextMenu::render(GatedDatabase& gatedDatabase, Windows* windows, const CADacomb::GUID& nodeId, const std::string& assetType, const std::string& portType) const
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
            if (windows && result.at("type").get<std::string>() == "CreateRigidBody")
            {
                windows->open("RigidBodyEdit");
                auto editWindow = std::dynamic_pointer_cast<RigidBodyEditWindow>(windows->get("RigidBodyEdit"));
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
            if (windows && result.at("type").get<std::string>() == "CreateSoftBody")
            {
                windows->open("SoftBodyEdit");
                auto editWindow = std::dynamic_pointer_cast<SoftBodyEditWindow>(windows->get("SoftBodyEdit"));
                if (editWindow)
                {
                    editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
                }
            }
        }
    }
    else if (portType == "FaceValues")
    {
        if (windows && ImGui::MenuItem("Calculate Connected Components..."))
        {
            windows->open("CalculateConnectedComponents");
            auto window = std::dynamic_pointer_cast<CalculateConnectedComponentsWindow>(windows->get("CalculateConnectedComponents"));
            if (window)
            {
                window->setTargetAsset(nodeId);
            }
        }

        if (windows && ImGui::MenuItem("Cluster by Normal..."))
        {
            windows->open("ClusterByNormal");
            auto window = std::dynamic_pointer_cast<ClusterByNormalWindow>(windows->get("ClusterByNormal"));
            if (window)
            {
                window->setTargetAsset(nodeId);
            }
        }
    }
    else if (portType == "Base")
    {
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
            if (windows && result.at("type").get<std::string>() == "CreateTextNote")
            {
                windows->open("TextNoteEdit");
                auto editWindow = std::dynamic_pointer_cast<TextNoteEditWindow>(windows->get("TextNoteEdit"));
                if (editWindow)
                {
                    editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
                }
            }
        }
    }
}
