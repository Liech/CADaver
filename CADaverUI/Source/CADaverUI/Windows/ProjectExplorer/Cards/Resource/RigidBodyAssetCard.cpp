#include "Windows/ProjectExplorer/Cards/Resource/RigidBodyAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

RigidBodyAssetCard::RigidBodyAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

RigidBodyAssetCard::~RigidBodyAssetCard() {}

void RigidBodyAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit RigidBody..."))
    {
        windows.open("RigidBodyEdit");
        auto editWindow = std::dynamic_pointer_cast<RigidBodyEditWindow>(windows.get("RigidBodyEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }

    ImGui::Separator();
}

void RigidBodyAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("RigidBodyEdit");
    auto editWindow = std::dynamic_pointer_cast<RigidBodyEditWindow>(windows.get("RigidBodyEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string RigidBodyAssetCard::getIcon() const
{
    return "RigidBodyResource";
}

bool RigidBodyAssetCard::canHide() const
{
    return false;
}

void RigidBodyAssetCard::renderCustomBody()
{
    nlohmann::json res = getGatedDatabase()
                           .execute({
                             {    "type",     "GetRigidBody" },
                             { "version",                  1 },
                             {   "asset", getId().toString() }
    })
                           .toJson();
    if (res.value("type", std::string()) != "GetRigidBody")
    {
        return;
    }

    bool isStatic = res.value("isStatic", false);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2.0f, 1.0f));
    std::string checkboxLabel = "Static##RigidBodyStatic_" + getId().toString();
    if (ImGui::Checkbox(checkboxLabel.c_str(), &isStatic))
    {
        getGatedDatabase().execute({
          {     "type",  "UpdateRigidBody" },
          {  "version",                  1 },
          {    "asset", getId().toString() },
          { "isStatic",           isStatic }
        });
    }
    ImGui::PopStyleVar();
}
