#include "Windows/ProjectExplorer/Cards/Resource/RigidBodyAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/RigidBody/RigidBodyAsset.h"
#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

RigidBodyAssetCard::RigidBodyAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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
    return "RigidBody";
}

bool RigidBodyAssetCard::canHide() const
{
    return true;
}

void RigidBodyAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* body = dynamic_cast<const RigidBodyAsset*>(readView.tryGetAsset(getId()));
    if (!body)
    {
        return;
    }

    bool isStatic = body->isStatic();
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
