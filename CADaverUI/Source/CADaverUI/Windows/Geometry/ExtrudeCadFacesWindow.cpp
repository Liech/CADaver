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

void ExtrudeCadFacesWindow::setTarget(const CADacomb::GUID& assetGuid, const std::set<size_t>& faceIndices)
{
    targetAssetGuid   = assetGuid;
    targetFaceIndices = faceIndices;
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
        ImGui::Text("Selected Faces: %zu", targetFaceIndices.size());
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

        bool canExtrude = !targetAssetGuid.isEmpty() && !targetFaceIndices.empty() && std::abs(distance) >= 1e-9;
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

    Windows*         win     = &getWindows();
    CADacomb::GUID   guid    = targetAssetGuid;
    std::set<size_t> indices = targetFaceIndices;
    double           dist    = distance;

    getDefer().defer(
      [win, guid, indices, dist]()
      {
          nlohmann::json indicesJson = nlohmann::json::array();
          for (size_t idx : indices)
          {
              indicesJson.push_back(idx);
          }

          Polyglot::Node command(nlohmann::json{
            {        "type", "ExtrudeCadFaces" },
            {     "version",                 1 },
            {   "assetGuid",   guid.toString() },
            { "faceIndices",       indicesJson },
            {    "distance",              dist }
          });
          win->executeAsync(command);
      });
}
