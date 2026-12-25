#include "Windows/ProjectExplorer/PortTag/Number/NumberPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Asset/ConstantNumberEditWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <limits>
#include <nlohmann/json.hpp>

NumberPortTag::NumberPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : PortTag(port, gatedDatabase, snapshot)
  , port(port)
{
}

NumberPortTag::~NumberPortTag() {}

bool NumberPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode NumberPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string NumberPortTag::getModeLabel() const
{
    return "Link";
}

size_t NumberPortTag::getConnectionLimit() const
{
    return std::numeric_limits<size_t>::max();
}

std::string NumberPortTag::getIconName() const
{
    return "Note";
}

std::string NumberPortTag::getDescription() const
{
    return "Links scalar Number assets (ConstantNumber or TimeNumber) as named uniforms.";
}

void NumberPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), getIconName(), gender, false, getColor(), IM_COL32(245, 248, 252, 255));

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
        pillRenderer.endTooltip(getDescription());
    }
}

void NumberPortTag::handleDragDrop() const
{
    PortPillRenderer::handleDragDrop(port, "Link", getGatedDatabase());
}

bool NumberPortTag::hasContextMenu() const
{
    return port->getGender() != CADacomb::SceneGraph::PortGender::Male;
}

void NumberPortTag::renderContextMenu(Windows& windows) const
{
    if (ImGui::MenuItem("Add Constant Number..."))
    {
        nlohmann::json result = getGatedDatabase()
                                  .execute({
                                    {    "type", "CreateConstantNumber" },
                                    { "version",                      1 },
                                    {    "name",               "Number" },
                                    {   "value",                    1.0 }
        })
                                  .toJson();
        if (result.value("type", std::string()) == "CreateConstantNumber")
        {
            std::string newAssetId = result.at("asset").get<std::string>();
            getGatedDatabase().execute({
              {    "type",      "ConnectNodeToPort" },
              { "version",                        1 },
              {    "port", port->getId().toString() },
              {    "node",               newAssetId },
              {    "mode",                   "Link" }
            });
            windows.open("ConstantNumberEdit");
            auto editWindow = std::dynamic_pointer_cast<ConstantNumberEditWindow>(windows.get("ConstantNumberEdit"));
            if (editWindow)
            {
                editWindow->setTarget(CADacomb::GUID(newAssetId));
            }
        }
    }

    if (ImGui::MenuItem("Add Time Number"))
    {
        nlohmann::json result = getGatedDatabase()
                                  .execute({
                                    {    "type", "CreateTimeNumber" },
                                    { "version",                  1 },
                                    {    "name",             "Time" }
        })
                                  .toJson();
        if (result.value("type", std::string()) == "CreateTimeNumber")
        {
            std::string newAssetId = result.at("asset").get<std::string>();
            getGatedDatabase().execute({
              {    "type",      "ConnectNodeToPort" },
              { "version",                        1 },
              {    "port", port->getId().toString() },
              {    "node",               newAssetId },
              {    "mode",                   "Link" }
            });
        }
    }
}
