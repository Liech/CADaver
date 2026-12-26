#include "Windows/ProjectExplorer/Cards/Geometry/TriangulationAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Conversion/Cad/ConvertClusteringToCadWindow.h"
#include "Windows/Conversion/Cad/ConvertStlToCadWindow.h"
#include "Windows/Conversion/Svo/StlToSvoConversionModal.h"
#include "Windows/Geometry/SimplifyMeshWindow.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

TriangulationAssetCard::TriangulationAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

TriangulationAssetCard::~TriangulationAssetCard() {}

void TriangulationAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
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

    if (ImGui::MenuItem("Simplify Mesh..."))
    {
        windows.open("SimplifyMesh");
        auto window = std::dynamic_pointer_cast<SimplifyMeshWindow>(windows.get("SimplifyMesh"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
        }
    }

    if (ImGui::BeginMenu("Converter"))
    {
        if (ImGui::MenuItem("SVO..."))
        {
            windows.open("StlToSvoConversion");
            auto modal = std::dynamic_pointer_cast<StlToSvoConversionModal>(windows.get("StlToSvoConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("CAD (from Clustering)..."))
        {
            windows.open("ConvertClusteringToCad");
            auto window = std::dynamic_pointer_cast<ConvertClusteringToCadWindow>(windows.get("ConvertClusteringToCad"));
            if (window)
            {
                window->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("CAD (Naive)..."))
        {
            windows.open("ConvertStlToCad");
            auto window = std::dynamic_pointer_cast<ConvertStlToCadWindow>(windows.get("ConvertStlToCad"));
            if (window)
            {
                window->setTargetAsset(assetGuid);
            }
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
}

void TriangulationAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string TriangulationAssetCard::getIcon() const
{
    return "Triangulation";
}

void TriangulationAssetCard::renderCustomBody()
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

    const Polyglot::Node& data = details.getData();
    size_t                triCount  = data.contains("triangleCount") ? data["triangleCount"].asSize() : 0;
    size_t vertCount = data.contains("vertexCount") ? data["vertexCount"].asSize() : 0;
    ImGui::TextDisabled("%s tris | %s verts", CardTextFormatter::formatCount(triCount).c_str(), CardTextFormatter::formatCount(vertCount).c_str());
}
