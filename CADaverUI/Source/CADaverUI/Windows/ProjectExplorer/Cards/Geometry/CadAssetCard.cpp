#include "Windows/ProjectExplorer/Cards/Geometry/CadAssetCard.h"

#include "Windows/Conversion/Cad/CadToStlConversionModal.h"
#include "Windows/Conversion/Cad/CadToSvoConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

CadAssetCard::CadAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

CadAssetCard::~CadAssetCard() {}

void CadAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows, const SceneGraphViewModel&, const SceneGraphNodeItem&) const
{
    const CADacomb::GUID& assetGuid = getId();

    if (ImGui::MenuItem("Save..."))
    {
        windows.open("SaveAsset");
        auto window = std::dynamic_pointer_cast<SaveAssetWindow>(windows.get("SaveAsset"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
        }
    }

    if (ImGui::BeginMenu("Converter"))
    {
        if (ImGui::MenuItem("STL..."))
        {
            windows.open("CadToStlConversion");
            auto modal = std::dynamic_pointer_cast<CadToStlConversionModal>(windows.get("CadToStlConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("SVO..."))
        {
            windows.open("CadToSvoConversion");
            auto modal = std::dynamic_pointer_cast<CadToSvoConversionModal>(windows.get("CadToSvoConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
}

void CadAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string CadAssetCard::getIcon() const
{
    return "Cad";
}
