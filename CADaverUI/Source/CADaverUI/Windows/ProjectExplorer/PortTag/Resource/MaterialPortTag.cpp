#include "Windows/ProjectExplorer/PortTag/Resource/MaterialPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <limits>
#include <vector>

MaterialPortTag::MaterialPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
  : PortTag(port, gatedDatabase, readView)
  , port(port)
{
}

MaterialPortTag::~MaterialPortTag() {}

bool MaterialPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode MaterialPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string MaterialPortTag::getModeLabel() const
{
    return "Link";
}

size_t MaterialPortTag::getConnectionLimit() const
{
    return 1;
}

std::string MaterialPortTag::getIconName() const
{
    return "MaterialResource";
}

std::string MaterialPortTag::getDescription() const
{
    return "Links a Material resource (color and table index).";
}

void MaterialPortTag::render() const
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

void MaterialPortTag::handleDragDrop(Windows& windows) const
{
    PortPillRenderer::handleDragDrop(port, "Link", getGatedDatabase(), windows);
}

bool MaterialPortTag::hasContextMenu() const
{
    return port->getGender() != CADacomb::SceneGraph::PortGender::Male;
}

void MaterialPortTag::renderContextMenu(Windows& windows) const
{
    if (ImGui::MenuItem("Add Material"))
    {
        std::string newAssetId = CADacomb::GUID::random().toString();
        windows.enqueue({
          {      "type",                                   "CreateMaterial" },
          {   "version",                                                  1 },
          { "assetGuid",                                         newAssetId },
          {      "name",                                         "Material" },
          {     "color", std::vector<Polyglot::Node>{ 0.75f, 0.78f, 0.82f } },
          {     "index",                                                  1 }
        });
        windows.enqueue({
          {    "type",      "ConnectNodeToPort" },
          { "version",                        1 },
          {    "port", port->getId().toString() },
          {    "node",               newAssetId },
          {    "mode",                   "Link" }
        });
    }
}
