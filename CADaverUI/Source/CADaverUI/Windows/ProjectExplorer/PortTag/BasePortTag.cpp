#include "Windows/ProjectExplorer/PortTag/BasePortTag.h"

#include "Execution/GatedDatabase.h"
#include "Utility/MatrixJson.h"
#include "Windows/Asset/Joint/JointEditWindow.h"
#include "Windows/Asset/TextNoteEditWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

BasePortTag::BasePortTag()
  : description("Attaches child assets in the scene hierarchy with a relative local offset.")
{
}

BasePortTag::BasePortTag(const std::string& description)
  : description(description)
{
}

BasePortTag::~BasePortTag() {}

bool BasePortTag::shouldDisplay(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const
{
    if (!isOutput)
    {
        return false;
    }
    return PortTag::shouldDisplay(port, connectionCount, isOutput);
}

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

size_t BasePortTag::getConnectionLimit(const SceneGraphPortItem& port, bool isOutput) const
{
    return isOutput ? port.getMaxAttachments() : port.getMaxLinks();
}

std::string BasePortTag::getIconName() const
{
    return "Children";
}

std::string BasePortTag::getDescription(const SceneGraphPortItem& port) const
{
    (void)port;
    return description;
}

bool BasePortTag::hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)node;
    (void)port;
    return true;
}

void BasePortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)port;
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

void BasePortTag::computeAttachBinding(GatedDatabase&            gatedDatabase,
                                       const CADacomb::GUID&     parentNodeId,
                                       const CADacomb::GUID&     childNodeId,
                                       const SceneGraphPortItem& parentPort,
                                       std::vector<double>&      outParentParameters,
                                       glm::dmat4&               outLocalOffset) const
{
    outParentParameters = parentPort.getDefaultParameters();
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

    if (childTfRes.at("type").get<std::string>() == "GetTransform" && parentTfRes.at("type").get<std::string>() == "GetTransform")
    {
        glm::dmat4 childWorld  = MatrixJson::fromJson(childTfRes.at("transform"));
        glm::dmat4 parentWorld = MatrixJson::fromJson(parentTfRes.at("transform"));
        outLocalOffset         = glm::inverse(parentWorld) * childWorld;
    }
}
