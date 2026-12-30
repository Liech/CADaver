#include "Windows/Generator/FunctionAssetGeneratorWindow.h"

#include "CADacomb/Math/Formula/FormulaLuaEmitter.h"
#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Generator/Presets/Basic/CustomTemplatePreset.h"
#include "Windows/Generator/Presets/Basic/GyroidSpherePreset.h"
#include "Windows/Generator/Presets/Basic/HollowCubeFramePreset.h"
#include "Windows/Generator/Presets/Basic/NoisyPlanetPreset.h"
#include "Windows/Generator/Presets/Basic/SphereSdfPreset.h"
#include "Windows/Generator/Presets/Basic/TerrainHeightfieldPreset.h"
#include "Windows/Generator/Presets/Basic/TorusSdfPreset.h"
#include "Windows/Generator/Presets/FoldingFractals/ApollonianGasketPreset.h"
#include "Windows/Generator/Presets/FoldingFractals/FractalCoralPreset.h"
#include "Windows/Generator/Presets/FoldingFractals/GyroidMengerHybridPreset.h"
#include "Windows/Generator/Presets/FoldingFractals/KaleidoscopicIcosahedralPreset.h"
#include "Windows/Generator/Presets/FoldingFractals/MengerSpongePreset.h"
#include "Windows/Generator/Presets/FoldingFractals/SierpinskiTetrahedronPreset.h"
#include "Windows/Generator/Presets/Fractals/AmazingSurfacePreset.h"
#include "Windows/Generator/Presets/Fractals/MandelboxFractalPreset.h"
#include "Windows/Generator/Presets/Fractals/MandelbulbFractalPreset.h"
#include "Windows/Generator/Presets/Fractals/MandelbulbPower3Preset.h"
#include "Windows/Generator/Presets/Fractals/PseudoKleinianPreset.h"
#include "Windows/Generator/Presets/Fractals/QuaternionJuliaPreset.h"
#include "Windows/Generator/Presets/FunctionAssetPreset.h"
#include "Windows/Windows.h"

#include <cstring>
#include <imgui.h>
#include <memory>

FunctionAssetGeneratorWindow::FunctionAssetGeneratorWindow()
{
    expressionBuffer.resize(65536, '\0');
    helperBuffer.resize(65536, '\0');
    resolutionComboBox.setResolution(static_cast<uint32_t>(resolution));
    initializePresets();
    selectPreset(0);
}

FunctionAssetGeneratorWindow::~FunctionAssetGeneratorWindow() {}

std::string FunctionAssetGeneratorWindow::getType() const
{
    return "FunctionAssetGenerator";
}

std::string FunctionAssetGeneratorWindow::getDescription() const
{
    return "Window: FunctionAssetGenerator\n"
           "Title: Function Asset Generator\n"
           "Purpose: Generates an SdfResource or Voxel1BitResource (linked into a BoxRegionAsset) from a Slang-dialect Formula mapping input[0..2] in [-1, 1]^3 to signed distance output[0] (< 0 "
           "inside).\n\n"
           "Parameters:\n"
           "  - Asset Name: Name of the generated asset (default: \"FunctionAsset\")\n"
           "  - Asset Type: Target asset type (SDF or SVO)\n"
           "  - Voxel Resolution: Cubic SVO grid resolution (16 to 16384, SVO target only)\n"
           "  - Preset: Built-in sample formulas or Custom default template\n"
           "  - Helper: Optional reusable Slang helper functions\n"
           "  - Formula Expression: Slang-dialect body setting output[0] from input[0], input[1], input[2] (supports perlin3d, fbm3d)\n\n"
           "Dispatched Commands: GenerateFunctionSdf / GenerateFunctionSvo (async)";
}

void FunctionAssetGeneratorWindow::initializePresets()
{
    presetNames.clear();
    presetFormulas.clear();

    std::vector<std::unique_ptr<FunctionAssetPreset>> presets;
    presets.push_back(std::make_unique<CustomTemplatePreset>());
    presets.push_back(std::make_unique<SphereSdfPreset>());
    presets.push_back(std::make_unique<TorusSdfPreset>());
    presets.push_back(std::make_unique<GyroidSpherePreset>());
    presets.push_back(std::make_unique<NoisyPlanetPreset>());
    presets.push_back(std::make_unique<HollowCubeFramePreset>());
    presets.push_back(std::make_unique<TerrainHeightfieldPreset>());
    presets.push_back(std::make_unique<MandelbulbFractalPreset>());
    presets.push_back(std::make_unique<MandelboxFractalPreset>());
    presets.push_back(std::make_unique<QuaternionJuliaPreset>());
    presets.push_back(std::make_unique<MandelbulbPower3Preset>());
    presets.push_back(std::make_unique<AmazingSurfacePreset>());
    presets.push_back(std::make_unique<MengerSpongePreset>());
    presets.push_back(std::make_unique<SierpinskiTetrahedronPreset>());
    presets.push_back(std::make_unique<ApollonianGasketPreset>());
    presets.push_back(std::make_unique<KaleidoscopicIcosahedralPreset>());
    presets.push_back(std::make_unique<PseudoKleinianPreset>());
    presets.push_back(std::make_unique<FractalCoralPreset>());
    presets.push_back(std::make_unique<GyroidMengerHybridPreset>());

    for (const std::unique_ptr<FunctionAssetPreset>& preset : presets)
    {
        presetNames.push_back(preset->getName());
        presetFormulas.push_back(preset->getFormula());
    }
}

void FunctionAssetGeneratorWindow::selectPreset(int presetIndex)
{
    if (presetIndex < 0 || static_cast<size_t>(presetIndex) >= presetFormulas.size())
    {
        return;
    }

    selectedPresetIndex = presetIndex;
    setFormula(presetFormulas[static_cast<size_t>(presetIndex)]);
}

int FunctionAssetGeneratorWindow::getSelectedPresetIndex() const
{
    return selectedPresetIndex;
}

int FunctionAssetGeneratorWindow::getPresetCount() const
{
    return static_cast<int>(presetNames.size());
}

FunctionAssetTargetType FunctionAssetGeneratorWindow::getTargetType() const
{
    return targetType;
}

void FunctionAssetGeneratorWindow::setTargetType(FunctionAssetTargetType newTargetType)
{
    targetType = newTargetType;
}

const CADacomb::Formula& FunctionAssetGeneratorWindow::getFormula() const
{
    return formula;
}

void FunctionAssetGeneratorWindow::setFormula(const CADacomb::Formula& newFormula)
{
    formula = newFormula;
    syncBuffersFromFormula();
}

std::string FunctionAssetGeneratorWindow::emitLuaScript() const
{
    std::string emitted = CADacomb::FormulaLuaEmitter::emit(formula);
    emitted += "\nfunction sdf(x, y, z)\n";
    emitted += "    return " + formula.getName() + "({ x, y, z })[1]\n";
    emitted += "end\n";
    return emitted;
}

void FunctionAssetGeneratorWindow::syncBuffersFromFormula()
{
    const std::string& expr = formula.getExpression();
    if (expressionBuffer.size() <= expr.size())
    {
        expressionBuffer.resize(expr.size() + 1024, '\0');
    }
    std::memcpy(expressionBuffer.data(), expr.data(), expr.size());
    expressionBuffer[expr.size()] = '\0';

    const std::string& helper = formula.getHelper();
    if (helperBuffer.size() <= helper.size())
    {
        helperBuffer.resize(helper.size() + 1024, '\0');
    }
    std::memcpy(helperBuffer.data(), helper.data(), helper.size());
    helperBuffer[helper.size()] = '\0';
}

void FunctionAssetGeneratorWindow::syncFormulaFromBuffers()
{
    formula.setExpression(std::string(expressionBuffer.data()));
    formula.setHelper(std::string(helperBuffer.data()));
}

void FunctionAssetGeneratorWindow::startGenerate()
{
    if (!hasGatedDatabase() || !hasDefer())
    {
        return;
    }

    syncFormulaFromBuffers();

    Windows*                win         = &getWindows();
    uint32_t                dim         = static_cast<uint32_t>(resolution);
    std::string             name        = assetName;
    nlohmann::json          formulaJson = formula.toJson();
    FunctionAssetTargetType target      = targetType;

    getDefer().defer(
      [win, dim, name, formulaJson, target]()
      {
          if (target == FunctionAssetTargetType::Sdf)
          {
              Polyglot::Node command = {
                  {      "type",               "GenerateFunctionSdf" },
                  {   "version",                                   1 },
                  { "assetGuid", CADacomb::GUID::random().toString() },
                  { "assetName",                                name },
                  {   "formula",         Polyglot::Node(formulaJson) }
              };
              win->executeAsync(command);
              return;
          }

          Polyglot::Node command = {
              {      "type",               "GenerateFunctionSvo" },
              {   "version",                                   1 },
              { "assetGuid", CADacomb::GUID::random().toString() },
              { "assetName",                                name },
              { "dimension",                                 dim },
              {   "formula",         Polyglot::Node(formulaJson) }
          };
          win->executeAsync(command);
      });
}

void FunctionAssetGeneratorWindow::render()
{
    if (!isOpen() || !hasGatedDatabase())
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(640.0f, 600.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Function Asset Generator"))
    {
        handleEscapeClose();

        char nameBuffer[128];
        std::strncpy(nameBuffer, assetName.c_str(), sizeof(nameBuffer) - 1);
        nameBuffer[sizeof(nameBuffer) - 1] = '\0';
        if (ImGui::InputText("Asset Name", nameBuffer, sizeof(nameBuffer)))
        {
            assetName = std::string(nameBuffer);
        }

        const char* currentTargetLabel = (targetType == FunctionAssetTargetType::Sdf) ? "SDF" : "SVO (Voxel)";
        if (ImGui::BeginCombo("Asset Type", currentTargetLabel))
        {
            bool sdfSelected = (targetType == FunctionAssetTargetType::Sdf);
            if (ImGui::Selectable("SDF", sdfSelected))
            {
                targetType = FunctionAssetTargetType::Sdf;
            }
            if (sdfSelected)
            {
                ImGui::SetItemDefaultFocus();
            }

            bool svoSelected = (targetType == FunctionAssetTargetType::Voxel);
            if (ImGui::Selectable("SVO (Voxel)", svoSelected))
            {
                targetType = FunctionAssetTargetType::Voxel;
            }
            if (svoSelected)
            {
                ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        if (targetType == FunctionAssetTargetType::Voxel && resolutionComboBox.render())
        {
            resolution = static_cast<int>(resolutionComboBox.getResolution());
        }

        const char* currentPresetLabel = presetNames[static_cast<size_t>(selectedPresetIndex)].c_str();
        if (ImGui::BeginCombo("Sample Formula", currentPresetLabel))
        {
            for (int i = 0; i < static_cast<int>(presetNames.size()); i++)
            {
                bool isSelected = (i == selectedPresetIndex);
                if (ImGui::Selectable(presetNames[static_cast<size_t>(i)].c_str(), isSelected))
                {
                    selectPreset(i);
                }
                if (isSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        ImGui::TextWrapped("Slang Formula: input[0..2] = (x, y, z) in [-1, 1]^3, set output[0] < 0 inside (auto-pruned SDF). Built-ins: perlin3d, fbm3d.");

        if (ImGui::CollapsingHeader("Helper Functions (Slang)"))
        {
            if (ImGui::InputTextMultiline("##FormulaHelper", helperBuffer.data(), helperBuffer.size(), ImVec2(-1.0f, 120.0f), ImGuiInputTextFlags_AllowTabInput))
            {
                formula.setHelper(std::string(helperBuffer.data()));
            }
        }

        ImGui::TextUnformatted("Expression (Slang):");
        ImVec2 editorSize(-1.0f, ImGui::GetContentRegionAvail().y - 44.0f);
        if (editorSize.y < 140.0f)
        {
            editorSize.y = 140.0f;
        }

        if (ImGui::InputTextMultiline("##FormulaExpression", expressionBuffer.data(), expressionBuffer.size(), editorSize, ImGuiInputTextFlags_AllowTabInput))
        {
            formula.setExpression(std::string(expressionBuffer.data()));
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        const char* buttonLabel = (targetType == FunctionAssetTargetType::Sdf) ? "Generate SDF" : "Generate SVO";
        if (ImGui::Button(buttonLabel, ImVec2(180.0f, 0.0f)))
        {
            startGenerate();
            close();
        }
    }
    ImGui::End();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Math/Formula/FormulaLuaEvaluator.h"
#include "Core/Utility/LuaSVOField.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("FunctionAssetGeneratorWindow/InitialStateAndTargetSelection")
{
    FunctionAssetGeneratorWindow window;
    CHECK(window.getType() == "FunctionAssetGenerator");
    CHECK_FALSE(window.getDescription().empty());
    CHECK_FALSE(window.isOpen());
    CHECK(window.getTargetType() == FunctionAssetTargetType::Sdf);
    CHECK(window.getPresetCount() >= 7);
    CHECK(window.getSelectedPresetIndex() == 0);
    CHECK_FALSE(window.getFormula().getExpression().empty());

    window.setTargetType(FunctionAssetTargetType::Voxel);
    CHECK(window.getTargetType() == FunctionAssetTargetType::Voxel);

    window.selectPreset(2);
    CHECK(window.getSelectedPresetIndex() == 2);
    CHECK(window.getFormula().getHelper().find("sdTorus") != std::string::npos);

    window.open();
    CHECK(window.isOpen());

    window.close();
    CHECK_FALSE(window.isOpen());
}

TEST_CASE("FunctionAssetGeneratorWindow/AllPresetsCompileAndEvaluateAsSdf")
{
    FunctionAssetGeneratorWindow window;
    for (int i = 0; i < window.getPresetCount(); i++)
    {
        window.selectPreset(i);
        CADacomb::FormulaLuaEvaluator evaluator;
        std::string                   error;
        REQUIRE(evaluator.compile(window.getFormula(), error));
        CHECK(error.empty());

        std::vector<float> out = evaluator.evaluate({ 0.0f, 0.0f, 0.0f });
        REQUIRE(out.size() == 1);
    }
}

TEST_CASE("FunctionAssetGeneratorWindow/AllPresetsGenerateValidSVO")
{
    FunctionAssetGeneratorWindow window;
    for (int i = 0; i < window.getPresetCount(); i++)
    {
        window.selectPreset(i);
        std::string error;
        auto        svo = LuaSVOField::generateSVO(16, window.emitLuaScript(), error);
        REQUIRE(svo != nullptr);
        CHECK(error.empty());
    }
}
#endif
