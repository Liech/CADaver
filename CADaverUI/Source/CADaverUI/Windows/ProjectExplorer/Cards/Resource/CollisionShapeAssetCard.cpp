#include "Windows/ProjectExplorer/Cards/Resource/CollisionShapeAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/CollisionShape/CollisionShapeResource.h"
#include "Windows/Asset/Specialized/CollisionShapeEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>

CollisionShapeAssetCard::CollisionShapeAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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

void CollisionShapeAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* shape = dynamic_cast<const CollisionShapeResource*>(readView.tryGetAsset(getId()));
    if (!shape)
    {
        return;
    }

    ImGui::TextDisabled("Friction %.2f | Restitution %.2f", shape->getFriction(), shape->getRestitution());
}
