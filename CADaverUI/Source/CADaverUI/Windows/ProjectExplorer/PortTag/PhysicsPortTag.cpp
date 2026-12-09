#include "Windows/ProjectExplorer/PortTag/PhysicsPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Asset/SoftBodyEditWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

PhysicsPortTag::PhysicsPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port)
  : port(port)
{
}

PhysicsPortTag::~PhysicsPortTag() {}

bool PhysicsPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode PhysicsPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string PhysicsPortTag::getModeLabel() const
{
    return "Link";
}

size_t PhysicsPortTag::getConnectionLimit() const
{
    return 1;
}

std::string PhysicsPortTag::getIconName() const
{
    return "RigidBodyResource";
}

std::string PhysicsPortTag::getDescription() const
{
    return "Links a RigidBody or SoftBody simulation resource to this asset.";
}

void PhysicsPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "RigidBodyResource", gender, false, IM_COL32(128, 128, 128, 255), IM_COL32(245, 248, 252, 255));

    if (hovered)
    {
        ImGui::BeginTooltip();
        ImGui::TextUnformatted(port->getName().c_str());
        ImGui::Spacing();
        if (ImGui::BeginTable("##PortTooltipTable", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingFixedFit))
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Adapter");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(CADacomb::SceneGraph::toString(gender).c_str());

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Type");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(port->getType().c_str());

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Mode");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Link");

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Port");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(port->getClassName().c_str());

            ImGui::EndTable();
        }
        ImGui::Spacing();
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 240.0f);
        ImGui::TextDisabled("%s", "Links a RigidBody or SoftBody simulation resource to this asset.");
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

bool PhysicsPortTag::hasContextMenu() const
{
    return true;
}

void PhysicsPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const
{
    nlohmann::json ownerRes = gatedDatabase
                                .execute({
                                  {    "type",           "GetPortOwner" },
                                  { "version",                        1 },
                                  {    "port", port->getId().toString() }
    })
                                .toJson();
    if (ownerRes.at("type").get<std::string>() != "GetPortOwner")
    {
        return;
    }
    CADacomb::GUID nodeId(ownerRes.at("node").get<std::string>());
    std::string    assetType = ownerRes.at("assetType").get<std::string>();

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
