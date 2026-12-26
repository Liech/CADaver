#include "Windows/ProjectExplorer/PortTag/Sdf/SdfPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Asset/CurveSdfEditWindow.h"
#include "Windows/Asset/SdfEditWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <nlohmann/json.hpp>

SdfPortTag::SdfPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : PortTag(port, gatedDatabase, snapshot)
  , port(port)
{
}

SdfPortTag::~SdfPortTag() {}

bool SdfPortTag::isAttachPort() const
{
    return true;
}

CADacomb::SceneGraph::ConnectionMode SdfPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Attach;
}

std::string SdfPortTag::getModeLabel() const
{
    return "Attach";
}

size_t SdfPortTag::getConnectionLimit() const
{
    return port->getMaxAttachments();
}

std::string SdfPortTag::getIconName() const
{
    return "Sdf";
}

std::string SdfPortTag::getDescription() const
{
    if (port->getGender() == CADacomb::SceneGraph::PortGender::Male)
    {
        return "Mounts this SDF as a CSG child onto a parent SDF Add, Subtract, or Intersect port.";
    }
    if (port->getClassName() == "SdfSubtractPort")
    {
        return "Roadblock port: subtracts attached child SDF assets from this SDF.";
    }
    if (port->getClassName() == "SdfIntersectPort")
    {
        return "Roadblock port: intersects this SDF with attached child SDF assets.";
    }
    return "Roadblock port: adds (unions) attached child SDF assets onto this SDF.";
}

void SdfPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    bool                             isMale = gender == CADacomb::SceneGraph::PortGender::Male;
    bool                             active = !isMale || getConnections() > 0;
    ImU32                            color  = getColor();
    if (!isMale)
    {
        if (port->getClassName() == "SdfAddPort")
        {
            color = IM_COL32(95, 205, 130, 255);
        }
        else if (port->getClassName() == "SdfSubtractPort")
        {
            color = IM_COL32(225, 85, 85, 255);
        }
        else if (port->getClassName() == "SdfIntersectPort")
        {
            color = IM_COL32(95, 165, 240, 255);
        }
    }
    PortPillRenderer pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool             hovered = pillRenderer.drawPill(port->getId().toString(), "Sdf", gender, true, color, IM_COL32(20, 22, 26, 255), !active);

    if (hovered)
    {
        pillRenderer.beginTooltip(port->getName());
        if (pillRenderer.beginTooltipTable())
        {
            pillRenderer.renderTooltipRow("Adapter", CADacomb::SceneGraph::toString(gender));
            pillRenderer.renderTooltipRow("Type", port->getType());
            pillRenderer.renderTooltipRow("Mode", "Attach");
            if (isMale)
            {
                pillRenderer.renderTooltipRow("Status", active ? "Connected" : "Idle");
            }
            pillRenderer.renderTooltipRow("Port", port->getClassName());
            pillRenderer.endTooltipTable();
        }
        pillRenderer.endTooltip(getDescription());
    }
}

void SdfPortTag::handleDragDrop() const
{
    PortPillRenderer::handleDragDrop(port, "Attach", getGatedDatabase());
}

bool SdfPortTag::hasContextMenu() const
{
    return port->getGender() != CADacomb::SceneGraph::PortGender::Male;
}

void SdfPortTag::renderContextMenu(Windows& windows) const
{
    if (ImGui::MenuItem("Add Child SDF..."))
    {
        nlohmann::json formulaJson = {
            {     "Version",                                                                                1 },
            {        "Name",                                                                            "sdf" },
            {  "InputCount",                                                                                3 },
            { "OutputCount",                                                                                1 },
            {      "Helper",                                                                               "" },
            {  "Expression", "float3 p = float3(input[0], input[1], input[2]);\noutput[0] = length(p) - 0.5;" }
        };
        nlohmann::json result = getGatedDatabase()
                                  .execute({
                                    {      "type",       "GenerateFunctionSdf" },
                                    {   "version",                           1 },
                                    { "assetName",                  "ChildSdf" },
                                    {   "formula", Polyglot::Node(formulaJson) }
        })
                                  .toJson();
        if (result.value("type", std::string()) == "GenerateFunctionSdf")
        {
            std::string newAssetId = result.at("assetGuid").get<std::string>();
            getGatedDatabase().execute({
              {    "type",      "ConnectNodeToPort" },
              { "version",                        1 },
              {    "port", port->getId().toString() },
              {    "node",               newAssetId },
              {    "mode",                 "Attach" }
            });
            windows.open("SdfEdit");
            auto editWindow = std::dynamic_pointer_cast<SdfEditWindow>(windows.get("SdfEdit"));
            if (editWindow)
            {
                editWindow->setTargetAsset(CADacomb::GUID(newAssetId));
            }
        }
    }

    if (ImGui::MenuItem("Add Child Curve SDF..."))
    {
        nlohmann::json result = getGatedDatabase()
                                  .execute({
                                    {            "type",                    "CreateCurveSdf" },
                                    {         "version",                                   1 },
                                    {            "name",                          "CurveSdf" },
                                    {      "expression", "output[0] = curveDistance - 0.15;" },
                                    {          "helper",                                  "" },
                                    { "samplesPerCurve",                                   8 },
                                    {     "smoothBlend",                                 0.0 },
                                    {         "padding",                                 0.5 }
        })
                                  .toJson();
        if (result.value("type", std::string()) == "CreateCurveSdf")
        {
            std::string newAssetId = result.at("asset").get<std::string>();
            getGatedDatabase().execute({
              {    "type",      "ConnectNodeToPort" },
              { "version",                        1 },
              {    "port", port->getId().toString() },
              {    "node",               newAssetId },
              {    "mode",                 "Attach" }
            });
            windows.open("CurveSdfEdit");
            auto editWindow = std::dynamic_pointer_cast<CurveSdfEditWindow>(windows.get("CurveSdfEdit"));
            if (editWindow)
            {
                editWindow->setTargetAsset(CADacomb::GUID(newAssetId));
            }
        }
    }
}
