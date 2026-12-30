#include "Windows/Conversion/SdfToSvoConversionModal.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"

#include <imgui.h>

SdfToSvoConversionModal::SdfToSvoConversionModal()
  : assetComboBox(std::vector<std::string>{ "Sdf", "CurveSdf" })
{
}

SdfToSvoConversionModal::~SdfToSvoConversionModal() {}

std::string SdfToSvoConversionModal::getType() const
{
    return "SdfToSvoConversion";
}

std::string SdfToSvoConversionModal::getDescription() const
{
    return "Window: SdfToSvoConversion\n"
           "Title: Convert SDF to SVO\n"
           "Purpose: Dialog for voxelizing an SdfResource or CurveSdfResource into a Sparse Voxel Octree (SVO) resource.\n\n"
           "Parameters:\n"
           "  - Target Asset: SDF asset from the project to voxelize\n"
           "  - Voxel Resolution: Cubic SVO grid resolution (16, 32, 64, 128, 256, 512, default: 64)\n"
           "  - Delete original SDF asset: Removes the source SDF asset upon successful conversion\n\n"
           "Dispatched Command: ConvertSdfToSvo (async)";
}

void SdfToSvoConversionModal::setTargetAsset(const CADacomb::GUID& assetGuid)
{
    assetComboBox.setSelectedGuid(assetGuid);
    contextRegionGuid = CADacomb::GUID();
}

void SdfToSvoConversionModal::setContextRegion(const CADacomb::GUID& newContextRegionGuid)
{
    contextRegionGuid = newContextRegionGuid;
}

void SdfToSvoConversionModal::render()
{
    if (!isOpen() || !hasGatedDatabase())
    {
        return;
    }

    if (beginWindow("Convert SDF to SVO##SdfToSvoModal", ImGuiWindowFlags_AlwaysAutoResize))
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

void SdfToSvoConversionModal::executeConversion()
{
    if (!hasGatedDatabase() || !hasDefer())
    {
        return;
    }

    Windows*       win       = &getWindows();
    CADacomb::GUID guid      = assetComboBox.getSelectedGuid();
    CADacomb::GUID regionId  = contextRegionGuid;
    uint32_t       dim       = static_cast<uint32_t>(resolutionComboBox.getResolution());
    bool           delOrigin = deleteOrigin;

    getDefer().defer(
      [win, guid, regionId, dim, delOrigin]()
      {
          Polyglot::Node command = {
              {            "type",                   "ConvertSdfToSvo" },
              {         "version",                                   1 },
              { "resultAssetGuid", CADacomb::GUID::random().toString() },
              {       "assetGuid",                     guid.toString() },
              {      "regionGuid",                 regionId.toString() },
              {       "dimension",                                 dim },
              {    "deleteOrigin",                           delOrigin }
          };
          win->executeAsync(command);
      });
}
