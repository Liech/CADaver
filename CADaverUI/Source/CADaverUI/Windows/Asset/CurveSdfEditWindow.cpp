#include "Windows/Asset/CurveSdfEditWindow.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Sdf/CurveSdfResource.h"
#include "Windows/Windows.h"

#include <algorithm>
#include <cstring>
#include <imgui.h>

CurveSdfEditWindow::CurveSdfEditWindow()
  : assetComboBox("CurveSdf")
  , helperBuffer(16384, '\0')
  , expressionBuffer(16384, '\0')
{
}

CurveSdfEditWindow::~CurveSdfEditWindow() {}

std::string CurveSdfEditWindow::getType() const
{
    return "CurveSdfEdit";
}

std::string CurveSdfEditWindow::getDescription() const
{
    return "Window: CurveSdfEdit\n"
           "Title: Edit Curve SDF\n"
           "Purpose: Live inspector and formula editor for a CurveSdfResource.\n\n"
           "Parameters:\n"
           "  - Target Asset: CurveSdf asset to edit\n"
           "  - Samples Per Curve: Polyline sampling resolution along each linked curve\n"
           "  - Smooth Blend: Smooth union radius between multiple curves (0 = hard min)\n"
           "  - Bounds Padding: Padding added around curve extents for raycast AABB\n"
           "  - Helper (Slang): Optional helper functions\n"
           "  - Expression (Slang): Per-curve SDF formula computing output[0]\n\n"
           "Dispatched Commands: GetCurveSdf, UpdateCurveSdf";
}

void CurveSdfEditWindow::setTargetAsset(const CADacomb::GUID& assetGuid)
{
    assetComboBox.setSelectedGuid(assetGuid);
    loadedAssetGuid = CADacomb::GUID();
    hasLoaded       = false;
    errorMessage.clear();
}

void CurveSdfEditWindow::render()
{
    const ProjectReadView* readView = getReadView();
    if (!isOpen() || !readView)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(580.0f, 580.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Edit Curve SDF##CurveSdfEditWindow"))
    {
        assetComboBox.render(*readView);

        CADacomb::GUID selectedGuid = assetComboBox.getSelectedGuid();
        if (!selectedGuid.isEmpty() && selectedGuid != loadedAssetGuid)
        {
            loadFromAsset();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (!hasLoaded)
        {
            ImGui::TextDisabled("Select a Curve SDF asset to edit.");
        }
        else
        {
            ImGui::TextDisabled("Linked Curves: %zu", linkedCurveCount);
            ImGui::Spacing();

            bool paramsChanged = false;
            if (ImGui::SliderInt("Samples / Curve", &samplesPerCurve, 2, 64))
            {
                paramsChanged = true;
            }
            if (ImGui::DragFloat("Smooth Blend", &smoothBlend, 0.005f, 0.0f, 5.0f, "%.3f"))
            {
                paramsChanged = true;
            }
            if (ImGui::DragFloat("Bounds Padding", &padding, 0.02f, 0.01f, 20.0f, "%.2f"))
            {
                paramsChanged = true;
            }
            if (ImGui::DragFloat("CSG Smoothness", &smoothness, 0.005f, 0.0f, 5.0f, "%.3f"))
            {
                paramsChanged = true;
            }
            if (paramsChanged)
            {
                applyUpdate();
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextDisabled("Variables: curveProgress, curveDistanceAlong, curveLength,");
            ImGui::TextDisabled("  curveOffsetRight, curveOffsetUp, curveDistance,");
            ImGui::TextDisabled("  globalProgress, curveIndex, curveCount");
            ImGui::Spacing();

            ImGui::Text("Helper (Slang)");
            ImGui::InputTextMultiline("##CurveSdfHelper", helperBuffer.data(), helperBuffer.size(), ImVec2(-1.0f, 100.0f), ImGuiInputTextFlags_AllowTabInput);

            ImGui::Spacing();
            ImGui::Text("Expression (Slang)");
            ImGui::InputTextMultiline("##CurveSdfExpression", expressionBuffer.data(), expressionBuffer.size(), ImVec2(-1.0f, 160.0f), ImGuiInputTextFlags_AllowTabInput);

            ImGui::Spacing();
            if (ImGui::Button("Apply Formula", ImVec2(140.0f, 0.0f)))
            {
                applyUpdate();
            }
            ImGui::SameLine();
            if (ImGui::Button("Reload", ImVec2(100.0f, 0.0f)))
            {
                loadFromAsset();
            }

            if (!errorMessage.empty())
            {
                ImGui::Spacing();
                ImGui::PushTextWrapPos(0.0f);
                ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s", errorMessage.c_str());
                ImGui::PopTextWrapPos();
            }
        }
    }
    ImGui::End();
}

void CurveSdfEditWindow::loadFromAsset()
{
    const ProjectReadView* readView     = getReadView();
    CADacomb::GUID         selectedGuid = assetComboBox.getSelectedGuid();
    if (!readView || selectedGuid.isEmpty())
    {
        return;
    }

    const auto* curveSdfAsset = dynamic_cast<const CurveSdfResource*>(readView->tryGetAsset(selectedGuid));
    if (curveSdfAsset)
    {
        samplesPerCurve  = static_cast<int>(curveSdfAsset->getSamplesPerCurve());
        smoothBlend      = static_cast<float>(curveSdfAsset->getSmoothBlend());
        padding          = static_cast<float>(curveSdfAsset->getPadding());
        smoothness       = static_cast<float>(curveSdfAsset->getSmoothness());
        linkedCurveCount = curveSdfAsset->countLinkedCurves(readView->getProject());

        const std::string& helper = curveSdfAsset->getFormula().getHelper();
        const std::string& expr   = curveSdfAsset->getFormula().getExpression();
        std::fill(helperBuffer.begin(), helperBuffer.end(), '\0');
        std::fill(expressionBuffer.begin(), expressionBuffer.end(), '\0');
        std::memcpy(helperBuffer.data(), helper.c_str(), std::min(helper.size(), helperBuffer.size() - 1));
        std::memcpy(expressionBuffer.data(), expr.c_str(), std::min(expr.size(), expressionBuffer.size() - 1));

        loadedAssetGuid = selectedGuid;
        hasLoaded       = true;
        errorMessage.clear();
    }
    else
    {
        hasLoaded    = false;
        errorMessage = "Failed to load Curve SDF asset.";
    }
}

void CurveSdfEditWindow::applyUpdate()
{
    if (loadedAssetGuid.isEmpty())
    {
        return;
    }

    errorMessage.clear();
    enqueueCommand({
      { "type", "UpdateCurveSdf" },
      { "version", 1 },
      { "assetGuid", loadedAssetGuid.toString() },
      { "expression", std::string(expressionBuffer.data()) },
      { "helper", std::string(helperBuffer.data()) },
      { "samplesPerCurve", static_cast<size_t>(std::clamp(samplesPerCurve, 2, 64)) },
      { "smoothBlend", static_cast<double>(std::max(smoothBlend, 0.0f)) },
      { "padding", static_cast<double>(std::max(padding, 0.01f)) },
      { "smoothness", static_cast<double>(std::max(smoothness, 0.0f)) }
    });
}
