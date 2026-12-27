#include "Windows/Conversion/Cad/CadToSvoConversionModal.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"

#include <imgui.h>

CadToSvoConversionModal::CadToSvoConversionModal()
  : assetComboBox("Cad")
{
}

CadToSvoConversionModal::~CadToSvoConversionModal() {}

std::string CadToSvoConversionModal::getType() const
{
    return "CadToSvoConversion";
}

std::string CadToSvoConversionModal::getDescription() const
{
    return "Window: CadToSvoConversion\n"
           "Title: Convert to SVO\n"
           "Purpose: Dialog for converting a STEP/CAD asset directly into a Sparse Voxel Octree (SVO) volumetric asset via intermediate triangulation.\n\n"
           "Parameters:\n"
           "  - Target Asset: CAD asset from the project to convert\n"
           "  - Voxel Resolution: Cubic SVO grid resolution (16, 32, 64, 128, 256, 512, default: 64)\n"
           "  - Tessellation Precision: Linear deflection tolerance for intermediate triangulation (0.001 to 1.0, default: 0.1)\n"
           "  - Delete original CAD asset: Removes the source CAD asset upon successful conversion\n\n"
           "Dispatched Command: ConvertCadToSvo (async)";
}

void CadToSvoConversionModal::setTargetAsset(const CADacomb::GUID& assetGuid)
{
    assetComboBox.setSelectedGuid(assetGuid);
}

void CadToSvoConversionModal::render()
{
    if (!isOpen() || !hasGatedDatabase())
    {
        return;
    }

    if (beginWindow("Convert to SVO##CadModal", ImGuiWindowFlags_AlwaysAutoResize))
    {
        (getReadView() ? assetComboBox.render(*getReadView()) : assetComboBox.render(getGatedDatabase()));
        ImGui::Spacing();

        resolutionComboBox.render();

        float p = static_cast<float>(precision);
        if (ImGui::SliderFloat("Tessellation Precision", &p, 0.001f, 1.0f, "%.3f", ImGuiSliderFlags_Logarithmic))
        {
            precision = static_cast<double>(p);
        }

        ImGui::Checkbox("Delete original CAD asset", &deleteOrigin);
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

void CadToSvoConversionModal::executeConversion()
{
    if (!hasGatedDatabase() || !hasDefer())
    {
        return;
    }

    GatedDatabase* db        = &getGatedDatabase();
    CADacomb::GUID guid      = assetComboBox.getSelectedGuid();
    double         prec      = precision;
    uint32_t       dim       = static_cast<uint32_t>(resolutionComboBox.getResolution());
    bool           delOrigin = deleteOrigin;

    getDefer().defer(
      [db, guid, prec, dim, delOrigin]()
      {
          Polyglot::Node command = {
              {            "type",                   "ConvertCadToSvo" },
              {         "version",                                   1 },
              { "resultAssetGuid", CADacomb::GUID::random().toString() },
              {       "assetGuid",                     guid.toString() },
              {       "precision",                                prec },
              {       "dimension",                                 dim },
              {    "deleteOrigin",                           delOrigin }
          };
          db->executeAsync(command);
      });
}
