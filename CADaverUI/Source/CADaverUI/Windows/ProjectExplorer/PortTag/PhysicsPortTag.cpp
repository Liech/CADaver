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

ImU32 PhysicsPortTag::getColor() const
{
    return getColorFromRegistry(port->getType());
}

void PhysicsPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "RigidBodyResource", gender, false, getColor(), IM_COL32(245, 248, 252, 255));

    if (hovered)
    {
        pillRenderer.beginTooltip(port->getName());
        if (pillRenderer.beginTooltipTable())
        {
            pillRenderer.renderTooltipRow("Adapter", CADacomb::SceneGraph::toString(gender));
            pillRenderer.renderTooltipRow("Type", port->getType());
            pillRenderer.renderTooltipRow("Mode", "Link");
            pillRenderer.renderTooltipRow("Port", port->getClassName());
            pillRenderer.endTooltipTable();
        }
        pillRenderer.endTooltip("Links a RigidBody or SoftBody simulation resource to this asset.");
    }
}

void PhysicsPortTag::handleDragDrop(GatedDatabase& gatedDatabase) const
{
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
        {
            std::string draggedNodeId(static_cast<const char*>(payload->Data));
            gatedDatabase.execute({
              {    "type",      "ConnectNodeToPort" },
              { "version",                        1 },
              {    "port", port->getId().toString() },
              {    "node",            draggedNodeId },
              {    "mode",                   "Link" }
            });
        }
        ImGui::EndDragDropTarget();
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
