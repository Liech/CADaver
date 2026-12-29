#include "Windows/ProjectExplorer/PortTag/BasePortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"
#include <memory>

#include <imgui.h>
#include <limits>
#include <memory>
#include <nlohmann/json.hpp>

BasePortTag::BasePortTag(const std::shared_ptr<CADacomb::SceneGraph::BasePort>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
  : PortTag(port, gatedDatabase, readView)
  , port(port)
{
}

BasePortTag::~BasePortTag() {}

bool BasePortTag::isAttachPort() const
{
    return true;
}

CADacomb::SceneGraph::ConnectionMode BasePortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Attach;
}

std::string BasePortTag::getModeLabel() const
{
    return "Attach";
}

size_t BasePortTag::getConnectionLimit() const
{
    return std::numeric_limits<size_t>::max();
}

std::string BasePortTag::getIconName() const
{
    return "Children";
}

std::string BasePortTag::getDescription() const
{
    return "Attaches child assets in the scene hierarchy with a relative local offset.";
}

void BasePortTag::render() const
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
            pillRenderer.endTooltipTable();
        }
        pillRenderer.endTooltip("Attaches child assets in the scene hierarchy with a relative local offset.");
    }
}

void BasePortTag::handleDragDrop(Windows& windows) const
{
    PortPillRenderer::handleDragDrop(port, "Attach", getGatedDatabase(), windows);
}

bool BasePortTag::hasContextMenu() const
{
    return true;
}

void BasePortTag::renderContextMenu(Windows& windows) const
{
    CADacomb::GUID nodeId;
    {
        std::unique_ptr<ProjectReadView>                        readView = getGatedDatabase().getReadView();
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph    = readView ? readView->getProject().getSceneGraph().lock() : nullptr;
        if (graph)
        {
            nodeId = graph->getPortOwner(port->getId());
        }
    }
    if (nodeId.isEmpty())
    {
        return;
    }

    if (ImGui::MenuItem("Add Node"))
    {
        windows.enqueue({
          {      "type",                        "CreateNode" },
          {   "version",                                   1 },
          { "assetGuid", CADacomb::GUID::random().toString() },
          {      "name",                              "Node" },
          {    "parent",                   nodeId.toString() }
        });
    }

    if (ImGui::MenuItem("Add Note"))
    {
        windows.enqueue({
          {      "type",                    "CreateTextNote" },
          {   "version",                                   1 },
          { "assetGuid", CADacomb::GUID::random().toString() },
          {      "name",                              "Note" },
          {      "text",                                  "" },
          {    "parent",                   nodeId.toString() }
        });
    }

    if (ImGui::MenuItem("Add Joint"))
    {
        windows.enqueue({
          {      "type",                       "CreateJoint" },
          {   "version",                                   1 },
          { "assetGuid", CADacomb::GUID::random().toString() },
          {      "name",                             "Joint" },
          {    "preset",                             "Hinge" },
          { "swingType",                           "Pyramid" },
          {    "parent",                   nodeId.toString() }
        });
    }

    if (ImGui::MenuItem("Add SDF"))
    {
        std::string    newAssetId  = CADacomb::GUID::random().toString();
        nlohmann::json formulaJson = {
            {     "Version",                                                                                1 },
            {        "Name",                                                                            "sdf" },
            {  "InputCount",                                                                                3 },
            { "OutputCount",                                                                                1 },
            {      "Helper",                                                                               "" },
            {  "Expression", "float3 p = float3(input[0], input[1], input[2]);\noutput[0] = length(p) - 0.5;" }
        };
        windows.enqueue({
          {      "type",       "GenerateFunctionSdf" },
          {   "version",                           1 },
          { "assetGuid",                  newAssetId },
          { "assetName",                       "Sdf" },
          {   "formula", Polyglot::Node(formulaJson) }
        });
        windows.enqueue({
          {    "type",      "ConnectNodeToPort" },
          { "version",                        1 },
          {    "port", port->getId().toString() },
          {    "node",               newAssetId },
          {    "mode",                 "Attach" }
        });
    }

    if (ImGui::MenuItem("Add Curve SDF"))
    {
        std::string newAssetId = CADacomb::GUID::random().toString();
        windows.enqueue({
          {            "type",                    "CreateCurveSdf" },
          {         "version",                                   1 },
          {       "assetGuid",                          newAssetId },
          {            "name",                          "CurveSdf" },
          {      "expression", "output[0] = curveDistance - 0.15;" },
          {          "helper",                                  "" },
          { "samplesPerCurve",                                   8 },
          {     "smoothBlend",                                 0.0 },
          {         "padding",                                 0.5 }
        });
        windows.enqueue({
          {    "type",      "ConnectNodeToPort" },
          { "version",                        1 },
          {    "port", port->getId().toString() },
          {    "node",               newAssetId },
          {    "mode",                 "Attach" }
        });
    }
}
