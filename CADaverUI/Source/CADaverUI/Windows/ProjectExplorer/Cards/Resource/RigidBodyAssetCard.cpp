#include "Windows/ProjectExplorer/Cards/Resource/RigidBodyAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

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
    return "RigidBody";
}

bool RigidBodyAssetCard::canHide() const
{
    return true;
}

void RigidBodyAssetCard::renderCustomBody()
{
    std::optional<AssetSnapshot> assetSnapshot = getSnapshot().findAsset(getId());
    if (!assetSnapshot.has_value())
    {
        return;
    }

    AssetDetailQuery details = assetSnapshot->getDetails();
    if (!details.isSuccess())
    {
        return;
    }

    const Polyglot::Node& data     = details.getData();
    bool                  isStatic = data.contains("isStatic") ? data["isStatic"].asBool() : false;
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
