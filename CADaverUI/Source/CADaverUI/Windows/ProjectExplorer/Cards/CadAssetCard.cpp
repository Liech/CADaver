#include "Windows/ProjectExplorer/Cards/CadAssetCard.h"

#include "Windows/Conversion/CadToStlConversionModal.h"
#include "Windows/Conversion/CadToSvoConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/ProjectExplorer/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

CadAssetCard::CadAssetCard() {}

CadAssetCard::~CadAssetCard() {}

void CadAssetCard::renderContextMenuItems(GatedDatabase&, Windows* windows, const SceneGraphViewModel&, const SceneGraphNodeItem& node) const
{
    if (!windows)
    {
        return;
    }

    const CADacomb::GUID& assetGuid = node.getNode();

    if (ImGui::MenuItem("Save..."))
    {
        windows->open("SaveAsset");
        auto window = std::dynamic_pointer_cast<SaveAssetWindow>(windows->get("SaveAsset"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
        }
    }

    if (ImGui::BeginMenu("Converter"))
    {
        if (ImGui::MenuItem("STL..."))
        {
            windows->open("CadToStlConversion");
            auto modal = std::dynamic_pointer_cast<CadToStlConversionModal>(windows->get("CadToStlConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("SVO..."))
        {
            windows->open("CadToSvoConversion");
            auto modal = std::dynamic_pointer_cast<CadToSvoConversionModal>(windows->get("CadToSvoConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
}
