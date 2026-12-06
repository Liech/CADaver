#include "UI/Curve/CurveDrawOverlay.h"

#include <imgui.h>

CurveDrawOverlay::CurveDrawOverlay() {}

CurveDrawOverlay::~CurveDrawOverlay() {}

CurveDrawOverlayAction CurveDrawOverlay::render(CurveKind& kind, CurveDrawPlane& plane, double& planeOffset, bool& closed, bool& interpolate, size_t pointCount)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x + viewport->Size.x * 0.5f, viewport->Pos.y + 40.0f), ImGuiCond_Always, ImVec2(0.5f, 0.0f));

    CurveDrawOverlayAction action = CurveDrawOverlayAction::None;

    if (ImGui::Begin("Draw Curve##CurveDrawOverlay", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings))
    {
        if (ImGui::RadioButton("Line", kind == CurveKind::Line))
        {
            kind = CurveKind::Line;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("Polyline", kind == CurveKind::Polyline))
        {
            kind = CurveKind::Polyline;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("Rectangle", kind == CurveKind::Rectangle))
        {
            kind = CurveKind::Rectangle;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("Circle", kind == CurveKind::Circle))
        {
            kind = CurveKind::Circle;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("Spline", kind == CurveKind::Spline))
        {
            kind = CurveKind::Spline;
        }

        if (plane == CurveDrawPlane::Custom)
        {
            ImGui::TextColored(ImVec4(0.30f, 0.85f, 1.0f, 1.0f), "Plane: Selected Face");
        }
        else
        {
            ImGui::TextUnformatted("Plane:");
            ImGui::SameLine();
            if (ImGui::RadioButton("XY", plane == CurveDrawPlane::XY))
            {
                plane = CurveDrawPlane::XY;
            }
            ImGui::SameLine();
            if (ImGui::RadioButton("XZ", plane == CurveDrawPlane::XZ))
            {
                plane = CurveDrawPlane::XZ;
            }
            ImGui::SameLine();
            if (ImGui::RadioButton("YZ", plane == CurveDrawPlane::YZ))
            {
                plane = CurveDrawPlane::YZ;
            }
            ImGui::SameLine();
            ImGui::SetNextItemWidth(80.0f);
            ImGui::DragScalar("Offset", ImGuiDataType_Double, &planeOffset, 0.1f, nullptr, nullptr, "%.2f");
        }

        if (kind == CurveKind::Polyline || kind == CurveKind::Spline)
        {
            ImGui::Checkbox("Closed", &closed);
            if (kind == CurveKind::Spline)
            {
                ImGui::SameLine();
                ImGui::Checkbox("Interpolate", &interpolate);
            }
        }

        ImGui::TextDisabled("LMB: place point (%zu) | Backspace: undo | Enter: finish | Esc: cancel", pointCount);

        bool canFinish = (kind == CurveKind::Polyline || kind == CurveKind::Spline) && (pointCount >= (closed ? 3 : 2));
        ImGui::BeginDisabled(!canFinish);
        if (ImGui::Button("Finish"))
        {
            action = CurveDrawOverlayAction::Finish;
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        ImGui::BeginDisabled(pointCount == 0);
        if (ImGui::Button("Undo Point"))
        {
            action = CurveDrawOverlayAction::UndoPoint;
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
        {
            action = CurveDrawOverlayAction::Cancel;
        }
    }
    ImGui::End();

    if (action == CurveDrawOverlayAction::None && !ImGui::GetIO().WantTextInput)
    {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape))
        {
            action = CurveDrawOverlayAction::Cancel;
        }
        else if (ImGui::IsKeyPressed(ImGuiKey_Backspace) && pointCount > 0)
        {
            action = CurveDrawOverlayAction::UndoPoint;
        }
        else if ((ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter)) && (kind == CurveKind::Polyline || kind == CurveKind::Spline) && pointCount >= (closed ? 3 : 2))
        {
            action = CurveDrawOverlayAction::Finish;
        }
    }

    return action;
}
