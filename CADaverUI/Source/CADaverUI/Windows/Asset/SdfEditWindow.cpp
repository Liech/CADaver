#include "Windows/Asset/SdfEditWindow.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Sdf/SdfResource.h"
#include "Windows/Windows.h"

#include <algorithm>
#include <cstring>
#include <imgui.h>

SdfEditWindow::SdfEditWindow()
  : assetComboBox("Sdf")
  , helperBuffer(16384, '\0')
  , expressionBuffer(16384, '\0')
{
}

SdfEditWindow::~SdfEditWindow() {}

std::string SdfEditWindow::getType() const
{
    return "SdfEdit";
}

std::string SdfEditWindow::getDescription() const
{
    return "Window: SdfEdit\n"
           "Title: Edit SDF\n"
           "Purpose: Live inspector and editor for modifying an existing SdfResource's Slang formula and CSG smoothness.\n\n"
           "Parameters:\n"
           "  - Target Asset: SDF resource from the project to inspect and edit\n"
           "  - CSG Smoothness: Smooth blending radius for CSG composition\n"
           "  - Helper (Slang): Transpilable helper functions\n"
           "  - Expression (Slang): SDF evaluation body computing output[0] from input[0..2]\n\n"
           "Dispatched Commands: GetSdfData, UpdateSdfAsset";
}

void SdfEditWindow::setTargetAsset(const CADacomb::GUID& assetGuid)
{
    assetComboBox.setSelectedGuid(assetGuid);
    contextRegionGuid = CADacomb::GUID();
    loadedAssetGuid   = CADacomb::GUID();
    hasLoaded         = false;
    errorMessage.clear();
}

void SdfEditWindow::setContextRegion(const CADacomb::GUID& newContextRegionGuid)
{
    contextRegionGuid = newContextRegionGuid;
}

void SdfEditWindow::render()
{
    const ProjectReadView* readView = getReadView();
    if (!isOpen() || !readView)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(560.0f, 520.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Edit SDF##SdfEditWindow"))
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
            ImGui::TextDisabled("Select an SDF asset to edit.");
        }
        else
        {
            if (ImGui::DragFloat("CSG Smoothness", &smoothness, 0.005f, 0.0f, 5.0f, "%.3f"))
            {
                applyUpdate();
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::Text("Helper (Slang)");
            ImGui::InputTextMultiline("##SdfHelper", helperBuffer.data(), helperBuffer.size(), ImVec2(-1.0f, 120.0f), ImGuiInputTextFlags_AllowTabInput);

            ImGui::Spacing();
            ImGui::Text("Expression (Slang)");
            ImGui::InputTextMultiline("##SdfExpression", expressionBuffer.data(), expressionBuffer.size(), ImVec2(-1.0f, 160.0f), ImGuiInputTextFlags_AllowTabInput);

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

void SdfEditWindow::loadFromAsset()
{
    const ProjectReadView* readView     = getReadView();
    CADacomb::GUID         selectedGuid = assetComboBox.getSelectedGuid();
    if (!readView || selectedGuid.isEmpty())
    {
        hasLoaded = false;
        return;
    }

    const auto* sdfResource = dynamic_cast<const SdfResource*>(readView->tryGetAsset(selectedGuid));
    if (sdfResource)
    {
        sdf             = sdfResource->getSdf();
        smoothness      = static_cast<float>(sdfResource->getSmoothness());
        loadedAssetGuid = selectedGuid;
        hasLoaded       = true;
        errorMessage.clear();
        syncBuffersFromSdf();
    }
    else
    {
        hasLoaded    = false;
        errorMessage = "Failed to load SDF asset.";
    }
}

void SdfEditWindow::applyUpdate()
{
    if (loadedAssetGuid.isEmpty())
    {
        return;
    }

    syncSdfFromBuffers();
    errorMessage.clear();

    enqueueCommand({
      {       "type",             "UpdateSdfAsset" },
      {    "version",                            1 },
      {  "assetGuid",   loadedAssetGuid.toString() },
      { "regionGuid", contextRegionGuid.toString() },
      {        "sdf", Polyglot::Node(sdf.toJson()) }
    });
}

void SdfEditWindow::syncBuffersFromSdf()
{
    std::string helper     = sdf.getFormula().getHelper();
    std::string expression = sdf.getFormula().getExpression();

    if (helper.size() + 1 > helperBuffer.size())
    {
        helperBuffer.resize(helper.size() + 4096, '\0');
    }
    std::fill(helperBuffer.begin(), helperBuffer.end(), '\0');
    std::memcpy(helperBuffer.data(), helper.c_str(), helper.size());

    if (expression.size() + 1 > expressionBuffer.size())
    {
        expressionBuffer.resize(expression.size() + 4096, '\0');
    }
    std::fill(expressionBuffer.begin(), expressionBuffer.end(), '\0');
    std::memcpy(expressionBuffer.data(), expression.c_str(), expression.size());
}

void SdfEditWindow::syncSdfFromBuffers()
{
    CADacomb::Formula updatedFormula = sdf.getFormula();
    updatedFormula.setHelper(std::string(helperBuffer.data()));
    updatedFormula.setExpression(std::string(expressionBuffer.data()));
    sdf.setFormula(updatedFormula);
    sdf.setSmoothness(static_cast<double>(std::max(smoothness, 0.0f)));
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SdfEditWindow/TypeAndDescription")
{
    SdfEditWindow window;
    CHECK(window.getType() == "SdfEdit");
    CHECK(!window.getDescription().empty());
}
#endif
