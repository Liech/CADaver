#include "Windows/ProjectExplorer/PortTag/CurvePortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointEditWindow.h"
#include "Windows/Asset/TextNoteEditWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <limits>
#include <memory>
#include <nlohmann/json.hpp>

CurvePortTag::CurvePortTag(const std::shared_ptr<CurvePort>& port)
  : port(port)
{
}

CurvePortTag::~CurvePortTag() {}

bool CurvePortTag::isAttachPort() const
{
    return true;
}

CADacomb::SceneGraph::ConnectionMode CurvePortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Attach;
}

std::string CurvePortTag::getModeLabel() const
{
    return "Attach";
}

size_t CurvePortTag::getConnectionLimit() const
{
    return std::numeric_limits<size_t>::max();
}

std::string CurvePortTag::getIconName() const
{
    return "Children";
}

std::string CurvePortTag::getDescription() const
{
    return "Attaches child assets along the curve by arc-length progress and axial twist.";
}

ImU32 CurvePortTag::getColor() const
{
    return getColorFromRegistry(port->getType());
}

void CurvePortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "Children", gender, true, getColor(), IM_COL32(20, 22, 26, 255));

    if (hovered)
    {
        pillRenderer.beginTooltip(port->getName());
        if (pillRenderer.beginTooltipTable())
        {
            pillRenderer.renderTooltipRow("Adapter", CADacomb::SceneGraph::toString(gender));
            pillRenderer.renderTooltipRow("Type", port->getType());
            pillRenderer.renderTooltipRow("Mode", "Attach");
            pillRenderer.renderTooltipRow("Port", port->getClassName());
            pillRenderer.renderTooltipRow("Parameters", "Progress [0..1], Twist (rad)");
            pillRenderer.endTooltipTable();
        }
        pillRenderer.endTooltip("Attaches child assets along the curve by arc-length progress and axial twist.");
    }
}

void CurvePortTag::handleDragDrop(GatedDatabase& gatedDatabase) const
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
              {    "mode",                 "Attach" }
            });
        }
        ImGui::EndDragDropTarget();
    }
}

bool CurvePortTag::hasContextMenu() const
{
    return true;
}

void CurvePortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const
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
