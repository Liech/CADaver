#include "Windows/ProjectExplorer/Cards/GradientAssetCard.h"

#include "CADacomb/Math/Interpolation/Gradient.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Asset/GradientEditWindow.h"
#include "Windows/Windows.h"

#include <algorithm>
#include <imgui.h>

GradientAssetCard::GradientAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

GradientAssetCard::~GradientAssetCard() {}

void GradientAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Gradient..."))
    {
        windows.open("GradientEdit");
        auto editWindow = std::dynamic_pointer_cast<GradientEditWindow>(windows.get("GradientEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void GradientAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("GradientEdit");
    auto editWindow = std::dynamic_pointer_cast<GradientEditWindow>(windows.get("GradientEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string GradientAssetCard::getIcon() const
{
    return "Gradient";
}

void GradientAssetCard::renderCustomBody()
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

    const Polyglot::Node& data      = details.getData();
    size_t                stopCount = data.contains("stopCount") ? data["stopCount"].asSize() : 0;
    ImGui::TextDisabled("%zu stops", stopCount);

    if (!data.contains("previewSamples") || !data["previewSamples"].isArray())
    {
        return;
    }

    const std::vector<Polyglot::Node>& samples = data["previewSamples"].asArray();
    if (samples.size() < 2)
    {
        return;
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2      origin   = ImGui::GetCursorScreenPos();
    float       width    = std::max(ImGui::GetContentRegionAvail().x - 8.0f, 80.0f);
    float       height   = 22.0f;

    ImVec2 pMin(origin.x, origin.y);
    ImVec2 pMax(origin.x + width, origin.y + height);
    drawList->AddRectFilled(pMin, pMax, IM_COL32(20, 22, 28, 255), 3.0f);

    std::vector<ImVec2> points;
    points.reserve(samples.size());
    for (size_t i = 0; i < samples.size(); i++)
    {
        float f  = static_cast<float>(i) / static_cast<float>(samples.size() - 1);
        float px = pMin.x + 2.0f + f * (width - 4.0f);
        float py = pMax.y - 2.0f - samples[i].asFloat() * (height - 4.0f);
        points.push_back(ImVec2(px, py));
    }

    drawList->AddPolyline(points.data(), static_cast<int>(points.size()), IM_COL32(82, 200, 255, 255), ImDrawFlags_None, 1.75f);
    drawList->AddRect(pMin, pMax, IM_COL32(70, 76, 90, 220), 3.0f);

    ImGui::Dummy(ImVec2(width, height + 2.0f));
}
