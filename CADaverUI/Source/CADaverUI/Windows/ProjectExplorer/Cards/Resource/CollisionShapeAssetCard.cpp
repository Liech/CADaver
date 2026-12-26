#include "Windows/ProjectExplorer/Cards/Resource/CollisionShapeAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Asset/Physics/CollisionShapeEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>

CollisionShapeAssetCard::CollisionShapeAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

CollisionShapeAssetCard::~CollisionShapeAssetCard() {}

void CollisionShapeAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Collision Shape..."))
    {
        windows.open("CollisionShapeEdit");
        auto editWindow = std::dynamic_pointer_cast<CollisionShapeEditWindow>(windows.get("CollisionShapeEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void CollisionShapeAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("CollisionShapeEdit");
    auto editWindow = std::dynamic_pointer_cast<CollisionShapeEditWindow>(windows.get("CollisionShapeEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string CollisionShapeAssetCard::getIcon() const
{
    return "CollisionShapeResource";
}

void CollisionShapeAssetCard::renderCustomBody()
{
    std::optional<AssetSnapshot> assetSnap = getSnapshot().findAsset(getId());
    if (!assetSnap.has_value())
    {
        return;
    }

    AssetDetailQuery details = assetSnap->getDetails();
    if (!details.isSuccess())
    {
        return;
    }

    const Polyglot::Node& data        = details.getData();
    double                friction    = data.contains("friction") ? data["friction"].asDouble() : 0.2;
    double                restitution = data.contains("restitution") ? data["restitution"].asDouble() : 0.0;

    ImGui::TextDisabled("Friction %.2f | Restitution %.2f", friction, restitution);
}
