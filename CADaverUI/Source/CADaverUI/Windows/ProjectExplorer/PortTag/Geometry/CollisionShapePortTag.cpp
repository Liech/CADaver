#include "Windows/ProjectExplorer/PortTag/Geometry/CollisionShapePortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"

#include <imgui.h>

CollisionShapePortTag::CollisionShapePortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
  : PortTag(port, gatedDatabase, readView)
  , port(port)
{
}

CollisionShapePortTag::~CollisionShapePortTag() {}

bool CollisionShapePortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode CollisionShapePortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string CollisionShapePortTag::getModeLabel() const
{
    return "Link";
}

size_t CollisionShapePortTag::getConnectionLimit() const
{
    return 1;
}

std::string CollisionShapePortTag::getIconName() const
{
    return "CollisionShapeResource";
}

std::string CollisionShapePortTag::getDescription() const
{
    return "Links a Collision Shape resource (surface friction and restitution) to mark this asset as collision geometry.";
}

void CollisionShapePortTag::render() const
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

void CollisionShapePortTag::handleDragDrop(Windows& windows) const
{
    PortPillRenderer::handleDragDrop(port, "Link", getGatedDatabase(), windows);
}

bool CollisionShapePortTag::hasContextMenu() const
{
    return port->getGender() != CADacomb::SceneGraph::PortGender::Male;
}

void CollisionShapePortTag::renderContextMenu(Windows& windows) const
{
    if (ImGui::MenuItem("Add Collision Shape"))
    {
        std::string newAssetId = CADacomb::GUID::random().toString();
        windows.enqueue({
          {        "type", "CreateCollisionShape" },
          {     "version",                      1 },
          {   "assetGuid",             newAssetId },
          {        "name",      "Collision Shape" },
          {    "friction",                    0.2 },
          { "restitution",                    0.0 }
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
