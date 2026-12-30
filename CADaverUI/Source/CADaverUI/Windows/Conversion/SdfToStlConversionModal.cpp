#include "Windows/Conversion/SdfToStlConversionModal.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"

#include <imgui.h>

SdfToStlConversionModal::SdfToStlConversionModal()
  : assetComboBox(std::vector<std::string>{ "Sdf", "CurveSdf" })
{
}

SdfToStlConversionModal::~SdfToStlConversionModal() {}

std::string SdfToStlConversionModal::getType() const
{
    return "SdfToStlConversion";
}

std::string SdfToStlConversionModal::getDescription() const
{
    return "Window: SdfToStlConversion\n"
           "Title: Convert SDF to STL (SurfaceNets)\n"
           "Purpose: Dialog for meshing an SdfResource or CurveSdfResource into a TriangulationAsset using SurfaceNets.\n\n"
           "Parameters:\n"
           "  - Target Asset: SDF asset from the project to mesh\n"
           "  - Grid Resolution: Sampling grid resolution (16, 32, 64, 128, 256, 512, default: 64)\n"
           "  - Delete original SDF asset: Removes the source SDF asset upon successful conversion\n\n"
           "Dispatched Command: ConvertSdfToStl (async)";
}

void SdfToStlConversionModal::setTargetAsset(const CADacomb::GUID& assetGuid)
{
    assetComboBox.setSelectedGuid(assetGuid);
    contextRegionGuid = CADacomb::GUID();
}

void SdfToStlConversionModal::setContextRegion(const CADacomb::GUID& newContextRegionGuid)
{
    contextRegionGuid = newContextRegionGuid;
}

void SdfToStlConversionModal::render()
{
    if (!isOpen() || !hasGatedDatabase())
    {
        return;
    }

    if (beginWindow("Convert SDF to STL##SdfToStlModal", ImGuiWindowFlags_AlwaysAutoResize))
    {
        (getReadView() ? assetComboBox.render(*getReadView()) : assetComboBox.render(getGatedDatabase()));
        ImGui::Spacing();

        resolutionComboBox.render();

        ImGui::Checkbox("Delete original SDF asset", &deleteOrigin);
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

void SdfToStlConversionModal::executeConversion()
{
    if (!hasGatedDatabase() || !hasDefer())
    {
        return;
    }

    Windows*       win        = &getWindows();
    CADacomb::GUID guid       = assetComboBox.getSelectedGuid();
    CADacomb::GUID regionId   = contextRegionGuid;
    uint32_t       resolution = static_cast<uint32_t>(resolutionComboBox.getResolution());
    bool           delOrigin  = deleteOrigin;

    getDefer().defer(
      [win, guid, regionId, resolution, delOrigin]()
      {
          Polyglot::Node command = {
              {            "type",                   "ConvertSdfToStl" },
              {         "version",                                   1 },
              { "resultAssetGuid", CADacomb::GUID::random().toString() },
              {       "assetGuid",                     guid.toString() },
              {      "regionGuid",                 regionId.toString() },
              {      "resolution",                          resolution },
              {    "deleteOrigin",                           delOrigin }
          };
          win->executeAsync(command);
      });
}
