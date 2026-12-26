#include "Windows/ProjectExplorer/PortTag/Physics/SoftBodyPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Asset/SoftBodyEditWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

SoftBodyPortTag::SoftBodyPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : PortTag(port, gatedDatabase, snapshot)
  , port(port)
{
}

SoftBodyPortTag::~SoftBodyPortTag() {}

bool SoftBodyPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode SoftBodyPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string SoftBodyPortTag::getModeLabel() const
{
    return "Link";
}

size_t SoftBodyPortTag::getConnectionLimit() const
{
    return 1;
}

std::string SoftBodyPortTag::getIconName() const
{
    return "SoftBodyResource";
}

std::string SoftBodyPortTag::getDescription() const
{
    return "Links a SoftBody simulation resource to this triangulation asset.";
}

void SoftBodyPortTag::render() const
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

void SoftBodyPortTag::handleDragDrop() const
{
    PortPillRenderer::handleDragDrop(port, "Link", getGatedDatabase());
}

bool SoftBodyPortTag::hasContextMenu() const
{
    return port->getGender() != CADacomb::SceneGraph::PortGender::Male;
}

void SoftBodyPortTag::renderContextMenu(Windows& windows) const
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

    if (ImGui::MenuItem("Add SoftBody..."))
    {
        nlohmann::json result = getGatedDatabase()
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
