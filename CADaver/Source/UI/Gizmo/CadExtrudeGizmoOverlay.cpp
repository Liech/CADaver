#include "UI/Gizmo/CadExtrudeGizmoOverlay.h"

#include <imgui.h>

#include <cmath>
#include <string>

CadExtrudeGizmoOverlay::CadExtrudeGizmoOverlay() {}

CadExtrudeGizmoOverlay::~CadExtrudeGizmoOverlay() {}

CadExtrudeOverlayAction CadExtrudeGizmoOverlay::render(size_t faceCount, double& distance)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x + viewport->Size.x * 0.5f, viewport->Pos.y + 40.0f), ImGuiCond_Always, ImVec2(0.5f, 0.0f));

    CadExtrudeOverlayAction action = CadExtrudeOverlayAction::None;
    std::string             title  = (faceCount == 1) ? "Extrude Face##CadExtrudeGizmoOverlay" : ("Extrude (" + std::to_string(faceCount) + " Faces)##CadExtrudeGizmoOverlay");

    if (ImGui::Begin(title.c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings))
    {
        if (distance > 1e-6)
        {
            ImGui::TextColored(ImVec4(0.25f, 0.85f, 0.52f, 1.0f), "Add (Union)");
        }
        else if (distance < -1e-6)
        {
            ImGui::TextColored(ImVec4(0.95f, 0.32f, 0.26f, 1.0f), "Cut (Difference)");
        }
        else
        {
            ImGui::TextDisabled("Drag arrow or enter distance");
        }

        double speed = 0.05;
        ImGui::SetNextItemWidth(160.0f);
        ImGui::DragScalar("Distance", ImGuiDataType_Double, &distance, static_cast<float>(speed), nullptr, nullptr, "%.3f");

        bool canApply = std::abs(distance) > 1e-6;
        ImGui::BeginDisabled(!canApply);
        if (ImGui::Button("Apply"))
        {
            action = CadExtrudeOverlayAction::Apply;
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
        {
            action = CadExtrudeOverlayAction::Cancel;
        }
    }
    ImGui::End();

    if (action == CadExtrudeOverlayAction::None && !ImGui::GetIO().WantTextInput)
    {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape))
        {
            action = CadExtrudeOverlayAction::Cancel;
        }
        else if ((ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter)) && std::abs(distance) > 1e-6)
        {
            action = CadExtrudeOverlayAction::Apply;
        }
    }

    return action;
}
