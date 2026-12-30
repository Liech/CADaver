#include "Windows/Conversion/Svo/SvoToStlConversionModal.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Geometry/Voxel/Voxel8BitResource.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

SvoToStlConversionModal::SvoToStlConversionModal()
  : assetComboBox("Voxel1Bit")
{
}

SvoToStlConversionModal::~SvoToStlConversionModal() {}

std::string SvoToStlConversionModal::getType() const
{
    return "SvoToStlConversion";
}

std::string SvoToStlConversionModal::getDescription() const
{
    return "Window: SvoToStlConversion\n"
           "Title: Convert to STL\n"
           "Purpose: Dialog for extracting a blocky boundary triangulation mesh asset from a Sparse Voxel Octree (SVO) volumetric asset at a chosen LOD depth.\n\n"
           "Parameters:\n"
           "  - Target Asset: Voxel asset from the project to mesh\n"
           "  - Target LOD Depth: Octree hierarchy depth level to extract (0 up to log2(dimension))\n"
           "  - Delete original SVO asset: Removes the source voxel asset upon successful conversion\n\n"
           "Dispatched Command: ConvertSvoToStl (async)";
}

void SvoToStlConversionModal::setTargetAsset(const CADacomb::GUID& assetGuid)
{
    assetComboBox.setSelectedGuid(assetGuid);
    contextRegionGuid = CADacomb::GUID();
}

void SvoToStlConversionModal::setContextRegion(const CADacomb::GUID& newContextRegionGuid)
{
    contextRegionGuid = newContextRegionGuid;
}

void SvoToStlConversionModal::render()
{
    if (!isOpen() || !hasGatedDatabase())
    {
        return;
    }

    if (beginWindow("Convert to STL##SvoModal", ImGuiWindowFlags_AlwaysAutoResize))
    {
        bool changed = (getReadView() ? assetComboBox.render(*getReadView()) : assetComboBox.render(getGatedDatabase()));
        if (changed || assetComboBox.getSelectedGuid() != lastTrackedGuid)
        {
            lastTrackedGuid = assetComboBox.getSelectedGuid();
            updateMaxDepthFromSelectedAsset(true);
        }
        else
        {
            updateMaxDepthFromSelectedAsset(false);
        }
        ImGui::Spacing();

        ImGui::SliderInt("Target LOD Depth", &targetDepth, 0, maxTreeDepth);

        ImGui::Checkbox("Delete original SVO asset", &deleteOrigin);
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        bool hasTarget = !assetComboBox.getSelectedGuid().isEmpty();
        ImGui::BeginDisabled(!hasTarget);
        if (ImGui::Button("Convert", ImVec2(120.0f, 0.0f)))
        {
            executeConversion();
            close();
        }
        ImGui::EndDisabled();

        ImGui::SetItemDefaultFocus();
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120.0f, 0.0f)))
        {
            close();
        }
    }
    ImGui::End();
}

void SvoToStlConversionModal::executeConversion()
{
    if (!hasGatedDatabase() || !hasDefer())
    {
        return;
    }

    Windows*       win       = &getWindows();
    CADacomb::GUID guid      = assetComboBox.getSelectedGuid();
    CADacomb::GUID regionId  = contextRegionGuid;
    int            depth     = targetDepth;
    bool           delOrigin = deleteOrigin;

    getDefer().defer(
      [win, guid, regionId, depth, delOrigin]()
      {
          Polyglot::Node command = {
              {            "type",                   "ConvertSvoToStl" },
              {         "version",                                   1 },
              { "resultAssetGuid", CADacomb::GUID::random().toString() },
              {       "assetGuid",                     guid.toString() },
              {      "regionGuid",                 regionId.toString() },
              {     "targetDepth",                               depth },
              {    "deleteOrigin",                           delOrigin }
          };
          win->executeAsync(command);
      });
}

void SvoToStlConversionModal::updateMaxDepthFromSelectedAsset(bool resetTargetToMax)
{
    if (!hasGatedDatabase() || assetComboBox.getSelectedGuid().isEmpty())
    {
        return;
    }

    const ProjectReadView*           view = getReadView();
    std::unique_ptr<ProjectReadView> owned;
    if (!view)
    {
        owned = getGatedDatabase().getReadView();
        view  = owned.get();
    }
    const Asset* asset = view ? view->tryGetAsset(assetComboBox.getSelectedGuid()) : nullptr;
    if (!asset)
    {
        return;
    }

    uint32_t dim = 0;
    if (const auto* v1 = dynamic_cast<const Voxel1BitResource*>(asset))
    {
        dim = static_cast<uint32_t>(v1->getDimension());
    }
    else if (const auto* v8 = dynamic_cast<const Voxel8BitResource*>(asset))
    {
        dim = static_cast<uint32_t>(v8->getDimension());
    }
    if (dim == 0)
    {
        return;
    }

    int      computedMax = 6;
    uint32_t d           = 0;
    while ((1u << d) < dim)
    {
        d++;
    }
    if (d > 0)
    {
        computedMax = static_cast<int>(d);
    }

    maxTreeDepth = computedMax;
    if (resetTargetToMax || targetDepth > maxTreeDepth || targetDepth < 0)
    {
        targetDepth = maxTreeDepth;
    }
}
