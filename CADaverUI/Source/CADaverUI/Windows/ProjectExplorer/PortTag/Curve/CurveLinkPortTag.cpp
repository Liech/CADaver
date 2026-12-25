#include "Windows/ProjectExplorer/PortTag/Curve/CurveLinkPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Asset/SplitCurveEditWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <limits>
#include <nlohmann/json.hpp>

CurveLinkPortTag::CurveLinkPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : PortTag(port, gatedDatabase, snapshot)
  , port(port)
{
}

CurveLinkPortTag::~CurveLinkPortTag() {}

bool CurveLinkPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode CurveLinkPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string CurveLinkPortTag::getModeLabel() const
{
    return "Link";
}

size_t CurveLinkPortTag::getConnectionLimit() const
{
    return std::numeric_limits<size_t>::max();
}

std::string CurveLinkPortTag::getIconName() const
{
    return "Curve";
}

std::string CurveLinkPortTag::getDescription() const
{
    return "Links one or more curves between curve assets and generators.";
}

void CurveLinkPortTag::render() const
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

void CurveLinkPortTag::handleDragDrop() const
{
    PortPillRenderer::handleDragDrop(port, "Link", getGatedDatabase());
}

bool CurveLinkPortTag::hasContextMenu() const
{
    return port->getGender() != CADacomb::SceneGraph::PortGender::Male;
}

void CurveLinkPortTag::renderContextMenu(Windows& windows) const
{
    if (ImGui::MenuItem("Add Split Curve..."))
    {
        nlohmann::json result = getGatedDatabase()
                                  .execute({
                                    {     "type", "CreateSplitCurve" },
                                    {  "version",                  1 },
                                    {     "name",       "SplitCurve" },
                                    {     "mode",       "FixedCount" },
                                    {    "count",                  8 },
                                    { "distance",                1.0 }
        })
                                  .toJson();
        if (result.value("type", std::string()) == "CreateSplitCurve")
        {
            std::string newAssetId = result.at("asset").get<std::string>();
            getGatedDatabase().execute({
              {    "type",      "ConnectNodeToPort" },
              { "version",                        1 },
              {    "port", port->getId().toString() },
              {    "node",               newAssetId },
              {    "mode",                   "Link" }
            });
            windows.open("SplitCurveEdit");
            auto editWindow = std::dynamic_pointer_cast<SplitCurveEditWindow>(windows.get("SplitCurveEdit"));
            if (editWindow)
            {
                editWindow->setTarget(CADacomb::GUID(newAssetId));
            }
        }
    }
}
