#include "Windows/ProjectExplorer/Cards/Geometry/SdfAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Asset/SdfEditWindow.h"
#include "Windows/Conversion/Sdf/SdfToStlConversionModal.h"
#include "Windows/Conversion/Sdf/SdfToSvoConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

SdfAssetCard::SdfAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

SdfAssetCard::~SdfAssetCard() {}

void SdfAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    const CADacomb::GUID& assetGuid = getId();

    if (ImGui::MenuItem("Edit SDF..."))
    {
        windows.open("SdfEdit");
        auto window = std::dynamic_pointer_cast<SdfEditWindow>(windows.get("SdfEdit"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
        }
    }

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
        if (ImGui::MenuItem("SVO..."))
        {
            windows.open("SdfToSvoConversion");
            auto modal = std::dynamic_pointer_cast<SdfToSvoConversionModal>(windows.get("SdfToSvoConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("STL (SurfaceNets)..."))
        {
            windows.open("SdfToStlConversion");
            auto modal = std::dynamic_pointer_cast<SdfToStlConversionModal>(windows.get("SdfToStlConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
}

void SdfAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("SdfEdit");
    auto window = std::dynamic_pointer_cast<SdfEditWindow>(windows.get("SdfEdit"));
    if (window)
    {
        window->setTargetAsset(getId());
    }
}

std::string SdfAssetCard::getIcon() const
{
    return "Sdf";
}

void SdfAssetCard::renderCustomBody()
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
    if (data.contains("expression"))
    {
        std::string preview = CardTextFormatter::formatSingleLinePreview(data["expression"].asString(), 48);
        if (!preview.empty())
        {
            ImGui::TextDisabled("%s", preview.c_str());
        }
    }
}
