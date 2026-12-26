#include "Windows/Asset/CurveSdfEditWindow.h"

#include "Core/Execution/GatedDatabase.h"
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
           "Purpose: Live inspector and formula editor for a CurveSdfAsset.\n\n"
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
    if (!openState || !gatedDatabase)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(580.0f, 580.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Edit Curve SDF##CurveSdfEditWindow", &openState))
    {
        (windows ? assetComboBox.render(windows->getProjectSnapshot()) : assetComboBox.render(*gatedDatabase));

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
    CADacomb::GUID selectedGuid = assetComboBox.getSelectedGuid();
    if (!gatedDatabase || selectedGuid.isEmpty())
    {
        return;
    }

    Polyglot::Node res = gatedDatabase->execute({
      {      "type",           "GetCurveSdf" },
      {   "version",                       1 },
      { "assetGuid", selectedGuid.toString() }
    });

    if (res.contains("type") && res["type"].asString() == "GetCurveSdf")
    {
        samplesPerCurve  = static_cast<int>(res["samplesPerCurve"].asSize());
        smoothBlend      = static_cast<float>(res["smoothBlend"].asDouble());
        padding          = static_cast<float>(res["padding"].asDouble());
        smoothness       = res.contains("smoothness") ? static_cast<float>(res["smoothness"].asDouble()) : 0.0f;
        linkedCurveCount = res["linkedCurveCount"].asSize();

        std::string helper = res["helper"].asString();
        std::string expr   = res["expression"].asString();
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
        errorMessage = res.contains("message") ? res["message"].asString() : "Failed to load Curve SDF asset.";
    }
}

void CurveSdfEditWindow::applyUpdate()
{
    if (!gatedDatabase || loadedAssetGuid.isEmpty())
    {
        return;
    }

    Polyglot::Node res = gatedDatabase->execute({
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

    if (res.contains("type") && res["type"].asString() == "Error")
    {
        errorMessage = res.contains("message") ? res["message"].asString() : "Failed to update Curve SDF asset.";
    }
    else
    {
        errorMessage.clear();
    }
}
