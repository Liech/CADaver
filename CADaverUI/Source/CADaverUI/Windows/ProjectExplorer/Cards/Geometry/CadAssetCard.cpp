#include "Windows/ProjectExplorer/Cards/Geometry/CadAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Conversion/Cad/CadToStlConversionModal.h"
#include "Windows/Conversion/Cad/CadToSvoConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

CadAssetCard::CadAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

CadAssetCard::~CadAssetCard() {}

void CadAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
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

void CadAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string CadAssetCard::getIcon() const
{
    return "Cad";
}

void CadAssetCard::renderCustomBody()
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
    size_t                faceCount     = data.contains("faceCount") ? data["faceCount"].asSize() : 0;
    size_t triangleCount = data.contains("triangleCount") ? data["triangleCount"].asSize() : 0;
    if (faceCount > 0)
    {
        ImGui::TextDisabled("%s faces | %s tris", CardTextFormatter::formatCount(faceCount).c_str(), CardTextFormatter::formatCount(triangleCount).c_str());
    }
    else
    {
        ImGui::TextDisabled("%s tris", CardTextFormatter::formatCount(triangleCount).c_str());
    }
}
