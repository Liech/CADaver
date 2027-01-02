#include "UI/Cad/CadEditOverlay.h"

#include <imgui.h>

CadEditOverlay::CadEditOverlay() {}

CadEditOverlay::~CadEditOverlay() {}

CadEditOverlayAction CadEditOverlay::render(bool placePointActive, size_t selectedVertexCount, size_t selectedFaceCount)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x + viewport->Size.x * 0.5f, viewport->Pos.y + 40.0f), ImGuiCond_Always, ImVec2(0.5f, 0.0f));

    CadEditOverlayAction action = CadEditOverlayAction::None;

    if (ImGui::Begin("CAD Edit##CadEditOverlay", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings))
    {
        if (placePointActive)
        {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.50f, 0.08f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.95f, 0.60f, 0.14f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.75f, 0.42f, 0.05f, 1.0f));
        }
        if (ImGui::Button("Place Point"))
        {
            action = CadEditOverlayAction::TogglePlacePoint;
        }
        if (placePointActive)
        {
            ImGui::PopStyleColor(3);
        }

        ImGui::SameLine();
        bool canConnect = (selectedVertexCount == 2);
        ImGui::BeginDisabled(!canConnect);
        if (ImGui::Button("Connect Vertices"))
        {
            action = CadEditOverlayAction::ConnectVertices;
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        bool canExtrude = (selectedFaceCount > 0);
        ImGui::BeginDisabled(!canExtrude);
        if (ImGui::Button("Extrude Face"))
        {
            action = CadEditOverlayAction::ExtrudeFaces;
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        if (ImGui::Button("Close"))
        {
            action = CadEditOverlayAction::Close;
        }

        if (placePointActive)
        {
            ImGui::TextDisabled("LMB on edge: place point | Esc: exit Place Point");
        }
        else
        {
            ImGui::TextDisabled("Select vertices/edges/faces normally | Esc: close");
        }
    }
    ImGui::End();

    if (action == CadEditOverlayAction::None && !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Escape))
    {
        action = placePointActive ? CadEditOverlayAction::TogglePlacePoint : CadEditOverlayAction::Close;
    }

    return action;
}
