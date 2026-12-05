#include "Windows/ProjectExplorer/Cards/TriangulationAssetCard.h"

#include "Windows/Conversion/ConvertClusteringToCadWindow.h"
#include "Windows/Conversion/ConvertStlToCadWindow.h"
#include "Windows/Conversion/StlToSvoConversionModal.h"
#include "Windows/Geometry/SimplifyMeshWindow.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/ProjectExplorer/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

TriangulationAssetCard::TriangulationAssetCard() {}

TriangulationAssetCard::~TriangulationAssetCard() {}

void TriangulationAssetCard::renderContextMenuItems(GatedDatabase&, Windows* windows, const SceneGraphViewModel&, const SceneGraphNodeItem& node) const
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

    if (ImGui::MenuItem("Simplify Mesh..."))
    {
        windows->open("SimplifyMesh");
        auto window = std::dynamic_pointer_cast<SimplifyMeshWindow>(windows->get("SimplifyMesh"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
        }
    }

    if (ImGui::BeginMenu("Converter"))
    {
        if (ImGui::MenuItem("SVO..."))
        {
            windows->open("StlToSvoConversion");
            auto modal = std::dynamic_pointer_cast<StlToSvoConversionModal>(windows->get("StlToSvoConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("CAD (from Clustering)..."))
        {
            windows->open("ConvertClusteringToCad");
            auto window = std::dynamic_pointer_cast<ConvertClusteringToCadWindow>(windows->get("ConvertClusteringToCad"));
            if (window)
            {
                window->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("CAD (Naive)..."))
        {
            windows->open("ConvertStlToCad");
            auto window = std::dynamic_pointer_cast<ConvertStlToCadWindow>(windows->get("ConvertStlToCad"));
            if (window)
            {
                window->setTargetAsset(assetGuid);
            }
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
}
