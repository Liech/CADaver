#include "Windows/Conversion/Svo/StlToSvoConversionModal.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"

#include <imgui.h>

StlToSvoConversionModal::StlToSvoConversionModal()
  : assetComboBox("Triangulation")
{
}

StlToSvoConversionModal::~StlToSvoConversionModal() {}

std::string StlToSvoConversionModal::getType() const
{
    return "StlToSvoConversion";
}

std::string StlToSvoConversionModal::getDescription() const
{
    return "Window: StlToSvoConversion\n"
           "Title: Convert to SVO\n"
           "Purpose: Dialog for voxelizing a triangulated STL mesh asset into a Sparse Voxel Octree (SVO) volumetric asset.\n\n"
           "Parameters:\n"
           "  - Target Asset: Triangulation asset from the project to voxelize\n"
           "  - Voxel Resolution: Cubic SVO grid resolution (16, 32, 64, 128, 256, 512, default: 64)\n"
           "  - Delete original STL asset: Removes the source triangulation asset upon successful conversion\n\n"
           "Dispatched Command: ConvertStlToSvo (async)";
}

void StlToSvoConversionModal::setTargetAsset(const CADacomb::GUID& assetGuid)
{
    assetComboBox.setSelectedGuid(assetGuid);
}

void StlToSvoConversionModal::render()
{
    if (!isOpen() || !hasGatedDatabase())
    {
        return;
    }

    if (beginWindow("Convert to SVO##StlModal", ImGuiWindowFlags_AlwaysAutoResize))
    {
        (getReadView() ? assetComboBox.render(*getReadView()) : assetComboBox.render(getGatedDatabase()));
        ImGui::Spacing();

        resolutionComboBox.render();

        ImGui::Checkbox("Delete original STL asset", &deleteOrigin);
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

void StlToSvoConversionModal::executeConversion()
{
    if (!hasGatedDatabase() || !hasDefer())
    {
        return;
    }

    GatedDatabase* db        = &getGatedDatabase();
    CADacomb::GUID guid      = assetComboBox.getSelectedGuid();
    uint32_t       dim       = static_cast<uint32_t>(resolutionComboBox.getResolution());
    bool           delOrigin = deleteOrigin;

    getDefer().defer(
      [db, guid, dim, delOrigin]()
      {
          Polyglot::Node command = {
              {            "type",                   "ConvertStlToSvo" },
              {         "version",                                   1 },
              { "resultAssetGuid", CADacomb::GUID::random().toString() },
              {       "assetGuid",                     guid.toString() },
              {       "dimension",                                 dim },
              {    "deleteOrigin",                           delOrigin }
          };
          db->executeAsync(command);
      });
}
