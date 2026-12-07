#include "Windows/ProjectExplorer/PortTag/Joint/JointBreakPortTag.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointBreakEditWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

JointBreakPortTag::JointBreakPortTag()
  : LinkPortTag("JointBreak", "Links force/torque breaking thresholds to this joint.")
{
}

JointBreakPortTag::~JointBreakPortTag() {}

bool JointBreakPortTag::hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)node;
    (void)port;
    return true;
}

void JointBreakPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)port;
    if (ImGui::MenuItem("Add Joint Break..."))
    {
        nlohmann::json result =
          gatedDatabase
            .execute({
              {      "type",        "CreateJointBreak" },
              {   "version",                         1 },
              {      "name",              "JointBreak" },
              {   "enabled",                      true },
              {  "maxForce",                     500.0 },
              { "maxTorque",                     100.0 },
              {    "target", node.getNode().toString() }
        })
            .toJson();
        if (result.at("type").get<std::string>() == "CreateJointBreak")
        {
            windows.open("JointBreakEdit");
            auto editWindow = std::dynamic_pointer_cast<JointBreakEditWindow>(windows.get("JointBreakEdit"));
            if (editWindow)
            {
                editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
            }
        }
    }
}
