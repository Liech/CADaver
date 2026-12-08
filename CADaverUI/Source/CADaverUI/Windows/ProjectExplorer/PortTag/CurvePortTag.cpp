#include "Windows/ProjectExplorer/PortTag/CurvePortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Execution/GatedDatabase.h"
#include "Utility/MatrixJson.h"
#include "Windows/Asset/Joint/JointEditWindow.h"
#include "Windows/Asset/TextNoteEditWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <limits>
#include <memory>
#include <nlohmann/json.hpp>

CurvePortTag::CurvePortTag(const std::shared_ptr<CurvePort>& port)
  : port(port)
  , baseTag(port)
{
}

CurvePortTag::~CurvePortTag() {}

bool CurvePortTag::canAcceptDrop(const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const CADacomb::GUID& draggedNodeId, bool isOutput) const
{
    return baseTag.canAcceptDrop(model, targetNode, draggedNodeId, isOutput);
}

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

void CurvePortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "Children", gender, true, IM_COL32(100, 160, 220, 255), IM_COL32(20, 22, 26, 255));

    if (hovered)
    {
        ImGui::BeginTooltip();
        ImGui::TextUnformatted(port->getName().c_str());
        ImGui::Spacing();
        if (ImGui::BeginTable("##PortTooltipTable", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingFixedFit))
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Adapter");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(CADacomb::SceneGraph::toString(gender).c_str());

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Type");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(port->getType().c_str());

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Mode");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Attach");

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Port");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(port->getClassName().c_str());

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Parameters");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Progress [0..1], Twist (rad)");

            ImGui::EndTable();
        }
        ImGui::Spacing();
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 240.0f);
        ImGui::TextDisabled("%s", "Attaches child assets along the curve by arc-length progress and axial twist.");
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

bool CurvePortTag::hasContextMenu(const SceneGraphNodeItem& node) const
{
    (void)node;
    return true;
}

void CurvePortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const
{
    const CADacomb::GUID& nodeId = node.getNode();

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

void CurvePortTag::computeAttachBinding(GatedDatabase&        gatedDatabase,
                                        const CADacomb::GUID& parentNodeId,
                                        const CADacomb::GUID& childNodeId,
                                        std::vector<double>&  outParentParameters,
                                        glm::dmat4&           outLocalOffset) const
{
    outParentParameters = port->getDefaultParameters();
    outLocalOffset      = glm::dmat4(1.0);

    nlohmann::json childTfRes  = gatedDatabase
                                   .execute({
                                     {    "type",         "GetTransform" },
                                     { "version",                      1 },
                                     {    "node", childNodeId.toString() }
    })
                                   .toJson();
    nlohmann::json parentTfRes = gatedDatabase
                                   .execute({
                                     {    "type",          "GetTransform" },
                                     { "version",                       1 },
                                     {    "node", parentNodeId.toString() }
    })
                                   .toJson();

    if (childTfRes.at("type").get<std::string>() != "GetTransform" || parentTfRes.at("type").get<std::string>() != "GetTransform")
    {
        return;
    }

    glm::dmat4 childWorld  = MatrixJson::fromJson(childTfRes.at("transform"));
    glm::dmat4 parentWorld = MatrixJson::fromJson(parentTfRes.at("transform"));

    const CADacomb::CAD::SplineSampler& sampler       = port->getSampler();
    glm::dvec3                          childLocalPos = glm::dvec3(glm::inverse(parentWorld) * childWorld[3]);
    double                              startProgress = sampler.findClosestProgress(childLocalPos);
    outParentParameters                               = { startProgress, 0.0 };
    glm::dmat4 portMatrix                             = sampler.getTransform(startProgress, 0.0);

    outLocalOffset = glm::inverse(parentWorld * portMatrix) * childWorld;
}
