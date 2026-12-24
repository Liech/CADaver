#include "Windows/ProjectExplorer/PortTag/BasePortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Asset/CurveSdfEditWindow.h"
#include "Windows/Asset/Joint/JointEditWindow.h"
#include "Windows/Asset/SdfEditWindow.h"
#include "Windows/Asset/TextNoteEditWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <limits>
#include <memory>
#include <nlohmann/json.hpp>

BasePortTag::BasePortTag(const std::shared_ptr<CADacomb::SceneGraph::BasePort>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : PortTag(port, gatedDatabase, snapshot)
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

void BasePortTag::handleDragDrop() const
{
    PortPillRenderer::handleDragDrop(port, "Attach", getGatedDatabase());
}

bool BasePortTag::hasContextMenu() const
{
    return true;
}

void BasePortTag::renderContextMenu(Windows& windows) const
{
    nlohmann::json ownerRes = getGatedDatabase()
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
        getGatedDatabase().execute({
          {    "type",      "CreateNode" },
          { "version",                 1 },
          {    "name",            "Node" },
          {  "parent", nodeId.toString() }
        });
    }

    if (ImGui::MenuItem("Add Note..."))
    {
        nlohmann::json result = getGatedDatabase()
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
        nlohmann::json result = getGatedDatabase()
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

    if (ImGui::MenuItem("Add SDF..."))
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
                                    { "assetName",                       "Sdf" },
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

    if (ImGui::MenuItem("Add Curve SDF..."))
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
