#include "Windows/Geometry/ExtrudeCadFacesWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"

#include <imgui.h>

#include <cmath>
#include <nlohmann/json.hpp>

ExtrudeCadFacesWindow::ExtrudeCadFacesWindow() {}

ExtrudeCadFacesWindow::~ExtrudeCadFacesWindow() {}

std::string ExtrudeCadFacesWindow::getType() const
{
    return "ExtrudeCadFaces";
}

std::string ExtrudeCadFacesWindow::getDescription() const
{
    return "Window: ExtrudeCadFaces\n"
           "Title: Extrude CAD Faces\n"
           "Purpose: Dialog for extruding selected B-Rep faces of a CadAsset along their outward normals.\n\n"
           "Parameters:\n"
           "  - Distance: Extrusion distance (positive adds material, negative cuts)\n\n"
           "Dispatched Command: ExtrudeCadFaces";
}

void ExtrudeCadFacesWindow::setTarget(const CADacomb::GUID& assetGuid, const std::set<long>& faceIds)
{
    targetAssetGuid = assetGuid;
    targetFaceIds   = faceIds;
    errorMessage.clear();
}

void ExtrudeCadFacesWindow::render()
{
    if (!isOpen() || !hasGatedDatabase())
    {
        return;
    }

    if (beginWindow("Extrude CAD Faces##ExtrudeCadFacesModal", ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text("Selected Faces: %zu", targetFaceIds.size());
        ImGui::Spacing();

        ImGui::InputDouble("Distance", &distance, 0.5, 5.0, "%.3f");
        ImGui::Spacing();

        if (!errorMessage.empty())
        {
            ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s", errorMessage.c_str());
            ImGui::Spacing();
        }

        ImGui::Separator();
        ImGui::Spacing();

        bool canExtrude = !targetAssetGuid.isEmpty() && !targetFaceIds.empty() && std::abs(distance) >= 1e-9;
        ImGui::BeginDisabled(!canExtrude);
        if (ImGui::Button("Extrude", ImVec2(120.0f, 0.0f)))
        {
            executeExtrusion();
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

void ExtrudeCadFacesWindow::executeExtrusion()
{
    if (!hasGatedDatabase() || !hasDefer())
    {
        return;
    }

    Windows*       win     = &getWindows();
    CADacomb::GUID guid    = targetAssetGuid;
    std::set<long> faceIds = targetFaceIds;
    double         dist    = distance;

    getDefer().defer(
      [win, guid, faceIds, dist]()
      {
          nlohmann::json faceIdsJson = nlohmann::json::array();
          for (long faceId : faceIds)
          {
              faceIdsJson.push_back(faceId);
          }

          Polyglot::Node command(nlohmann::json{
            {      "type", "ExtrudeCadFaces" },
            {   "version",                 2 },
            { "assetGuid",   guid.toString() },
            {   "faceIds",       faceIdsJson },
            {  "distance",              dist }
          });
          win->executeAsync(command);
      });
}
