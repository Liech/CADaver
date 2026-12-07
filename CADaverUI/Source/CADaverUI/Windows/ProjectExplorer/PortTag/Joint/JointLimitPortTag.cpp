#include "Windows/ProjectExplorer/PortTag/Joint/JointLimitPortTag.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointLimitEditWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

JointLimitPortTag::JointLimitPortTag()
  : LinkPortTag("JointLimit", "Links hard and soft angular/linear axis limits to this joint.")
{
}

JointLimitPortTag::~JointLimitPortTag() {}

bool JointLimitPortTag::hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)node;
    (void)port;
    return true;
}

void JointLimitPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)port;
    if (ImGui::MenuItem("Add Joint Limit..."))
    {
        nlohmann::json result = gatedDatabase
                                  .execute({
                                    {          "type",        "CreateJointLimit" },
                                    {       "version",                         1 },
                                    {          "name",              "JointLimit" },
                                    {          "axis",                "AngularZ" },
                                    {      "hardMode",                 "Limited" },
                                    {       "hardMin",                      -1.0 },
                                    {       "hardMax",                       1.0 },
                                    {   "softEnabled",                     false },
                                    {       "softMin",                      -0.5 },
                                    {       "softMax",                       0.5 },
                                    { "softStiffness",                      20.0 },
                                    {   "softDamping",                       2.0 },
                                    {      "friction",                       0.0 },
                                    {        "target", node.getNode().toString() }
        })
                                  .toJson();
        if (result.at("type").get<std::string>() == "CreateJointLimit")
        {
            windows.open("JointLimitEdit");
            auto editWindow = std::dynamic_pointer_cast<JointLimitEditWindow>(windows.get("JointLimitEdit"));
            if (editWindow)
            {
                editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
            }
        }
    }
}
