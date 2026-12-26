#include "Windows/Asset/SoftBodyEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"

#include <algorithm>
#include <array>
#include <imgui.h>
#include <vector>

SoftBodyEditWindow::SoftBodyEditWindow() {}

SoftBodyEditWindow::~SoftBodyEditWindow() {}

std::string SoftBodyEditWindow::getType() const
{
    return "SoftBodyEdit";
}

std::string SoftBodyEditWindow::getDescription() const
{
    return "Window: SoftBodyEdit\n"
           "Title: SoftBody\n"
           "Purpose: Dialog for viewing and editing SoftBodyResource instances.\n\n"
           "Parameters:\n"
           "  - SoftBody: ComboBox selecting the SoftBodyResource within the project\n"
           "  - Mode: Constraint topology (Balloon, InternalStruts, or Volumetric)\n"
           "  - Pressure: Internal gas pressure resistance (Pa, Balloon mode)\n"
           "  - Volume Compliance: Internal strut and tetrahedral volume compliance (InternalStruts and Volumetric modes)\n"
           "  - Internal Resolution: Voxel lattice resolution for Volumetric mode\n"
           "  - Edge Compliance: Surface stretch compliance (inverse stiffness)\n"
           "  - Bend Compliance: Surface bending compliance (inverse stiffness)\n"
           "  - Mass: Total soft body mass (kg)\n"
           "  - Damping: Linear velocity damping\n"
           "  - Friction: Surface contact friction\n"
           "  - Restitution: Surface contact bounciness [0..1]\n"
           "  - Solver Iterations: XPBD constraint solver iterations per step\n\n"
           "Dispatched Commands: CreateSoftBody, GetSoftBody, UpdateSoftBody, RemoveAsset";
}

void SoftBodyEditWindow::setTarget(const CADacomb::GUID& targetBodyGuid)
{
    currentBodyGuid = targetBodyGuid;
    needsSync       = true;
}

void SoftBodyEditWindow::render()
{
    if (!openState || !gatedDatabase || !defer)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(400.0f, 410.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("SoftBody", &openState))
    {
        handleEscapeClose();

        nlohmann::json assetsJson = gatedDatabase
                                      ->execute({
                                        {    "type", "GetAssets" },
                                        { "version",           1 }
        })
                                      .toJson();
        if (assetsJson.at("type").get<std::string>() != "GetAssets")
        {
            ImGui::End();
            return;
        }

        std::vector<nlohmann::json> bodies;
        for (const nlohmann::json& asset : assetsJson.at("assets"))
        {
            if (asset.at("type").get<std::string>() == "SoftBodyResource")
            {
                bodies.push_back(asset);
            }
        }

        if (bodies.empty())
        {
            ImGui::Spacing();
            ImGui::TextDisabled("No SoftBody resources in project.");
            ImGui::Spacing();

            if (ImGui::Button("New SoftBody", ImVec2(130.0f, 0.0f)))
            {
                defer->defer(
                  [this]()
                  {
                      nlohmann::json res = gatedDatabase
                                             ->execute({
                                               {               "type", "CreateSoftBody" },
                                               {            "version",                1 },
                                               {               "name",       "SoftBody" },
                                               {               "mode",     "Volumetric" },
                                               {               "mass",              1.0 },
                                               {           "pressure",           2000.0 },
                                               {     "edgeCompliance",           0.0001 },
                                               {     "bendCompliance",            0.001 },
                                               {   "volumeCompliance",           0.0002 },
                                               { "internalResolution",                5 },
                                               {            "damping",             0.25 },
                                               {           "friction",              0.4 },
                                               {        "restitution",              0.0 },
                                               {   "solverIterations",               12 },
                                               {             "target",               "" }
                      })
                                             .toJson();
                      if (res.at("type").get<std::string>() == "CreateSoftBody")
                      {
                          currentBodyGuid = CADacomb::GUID(res.at("asset").get<std::string>());
                          needsSync       = true;
                      }
                  });
            }

            ImGui::End();
            return;
        }

        int activeIdx = -1;
        for (size_t i = 0; i < bodies.size(); i++)
        {
            if (CADacomb::GUID(bodies[i].at("assetGuid").get<std::string>()) == currentBodyGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }

        if (activeIdx < 0)
        {
            activeIdx       = 0;
            currentBodyGuid = CADacomb::GUID(bodies[0].at("assetGuid").get<std::string>());
            needsSync       = true;
        }

        const nlohmann::json& activeBody  = bodies[static_cast<size_t>(activeIdx)];
        std::string           previewName = activeBody.at("name").get<std::string>();
        if (previewName.empty())
        {
            previewName = "SoftBody";
        }
        if (ImGui::BeginCombo("SoftBody", previewName.c_str()))
        {
            for (const nlohmann::json& body : bodies)
            {
                CADacomb::GUID bodyGuid   = CADacomb::GUID(body.at("assetGuid").get<std::string>());
                std::string    bodyName   = body.at("name").get<std::string>();
                bool           isSelected = (bodyGuid == currentBodyGuid);
                std::string    itemLabel  = (bodyName.empty() ? "SoftBody" : bodyName) + "##" + bodyGuid.toString();
                if (ImGui::Selectable(itemLabel.c_str(), isSelected))
                {
                    currentBodyGuid = bodyGuid;
                    needsSync       = true;
                }
            }
            ImGui::EndCombo();
        }

        if (needsSync)
        {
            nlohmann::json bodyRes = gatedDatabase
                                       ->execute({
                                         {    "type",              "GetSoftBody" },
                                         { "version",                          1 },
                                         {   "asset", currentBodyGuid.toString() }
            })
                                       .toJson();
            if (bodyRes.at("type").get<std::string>() == "GetSoftBody")
            {
                cachedMode               = bodyRes.at("mode").get<std::string>();
                cachedMass               = static_cast<float>(bodyRes.at("mass").get<double>());
                cachedPressure           = static_cast<float>(bodyRes.at("pressure").get<double>());
                cachedEdgeCompliance     = static_cast<float>(bodyRes.at("edgeCompliance").get<double>());
                cachedBendCompliance     = static_cast<float>(bodyRes.at("bendCompliance").get<double>());
                cachedVolumeCompliance   = static_cast<float>(bodyRes.at("volumeCompliance").get<double>());
                cachedInternalResolution = bodyRes.at("internalResolution").get<int>();
                cachedDamping            = static_cast<float>(bodyRes.at("damping").get<double>());
                cachedFriction           = static_cast<float>(bodyRes.at("friction").get<double>());
                cachedRestitution        = static_cast<float>(bodyRes.at("restitution").get<double>());
                cachedSolverIterations   = bodyRes.at("solverIterations").get<int>();
            }
            needsSync = false;
        }

        ImGui::Spacing();
        bool changed = false;

        ImGui::TextDisabled("Presets:");
        if (ImGui::Button("Balloon"))
        {
            cachedMode             = "Balloon";
            cachedPressure         = 2500.0f;
            cachedEdgeCompliance   = 0.0001f;
            cachedBendCompliance   = 0.001f;
            cachedDamping          = 0.1f;
            cachedFriction         = 0.3f;
            cachedRestitution      = 0.2f;
            cachedSolverIterations = 10;
            changed                = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Pillow"))
        {
            cachedMode               = "Volumetric";
            cachedPressure           = 0.0f;
            cachedEdgeCompliance     = 0.001f;
            cachedBendCompliance     = 0.005f;
            cachedVolumeCompliance   = 0.002f;
            cachedInternalResolution = 5;
            cachedDamping            = 0.5f;
            cachedFriction           = 0.6f;
            cachedRestitution        = 0.0f;
            cachedSolverIterations   = 12;
            changed                  = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Organ / Gel"))
        {
            cachedMode               = "Volumetric";
            cachedPressure           = 0.0f;
            cachedEdgeCompliance     = 0.0002f;
            cachedBendCompliance     = 0.001f;
            cachedVolumeCompliance   = 0.0001f;
            cachedInternalResolution = 6;
            cachedDamping            = 0.35f;
            cachedFriction           = 0.4f;
            cachedRestitution        = 0.0f;
            cachedSolverIterations   = 15;
            changed                  = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Firm Rubber"))
        {
            cachedMode             = "InternalStruts";
            cachedPressure         = 0.0f;
            cachedEdgeCompliance   = 0.0001f;
            cachedBendCompliance   = 0.0005f;
            cachedVolumeCompliance = 0.0002f;
            cachedDamping          = 0.25f;
            cachedFriction         = 0.7f;
            cachedRestitution      = 0.15f;
            cachedSolverIterations = 14;
            changed                = true;
        }

        ImGui::Spacing();
        const std::array<std::string, 3> modeNames = { "Balloon", "InternalStruts", "Volumetric" };
        if (ImGui::BeginCombo("Mode", cachedMode.c_str()))
        {
            for (const auto& modeName : modeNames)
            {
                bool isSelected = (cachedMode == modeName);
                if (ImGui::Selectable(modeName.c_str(), isSelected))
                {
                    cachedMode = modeName;
                    changed    = true;
                }
                if (isSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        if (cachedMode == "Balloon")
        {
            if (ImGui::DragFloat("Pressure", &cachedPressure, 25.0f, 0.0f, 100000.0f, "%.1f"))
            {
                cachedPressure = std::max(0.0f, cachedPressure);
                changed        = true;
            }
        }
        else
        {
            if (ImGui::DragFloat("Volume Compliance", &cachedVolumeCompliance, 0.0001f, 0.0f, 1.0f, "%.6f"))
            {
                cachedVolumeCompliance = std::max(0.0f, cachedVolumeCompliance);
                changed                = true;
            }
            if (cachedMode == "Volumetric")
            {
                if (ImGui::SliderInt("Internal Resolution", &cachedInternalResolution, 2, 12))
                {
                    cachedInternalResolution = std::clamp(cachedInternalResolution, 2, 12);
                    changed                  = true;
                }
            }
        }

        if (ImGui::DragFloat("Edge Compliance", &cachedEdgeCompliance, 0.0001f, 0.0f, 1.0f, "%.6f"))
        {
            cachedEdgeCompliance = std::max(0.0f, cachedEdgeCompliance);
            changed              = true;
        }
        if (ImGui::DragFloat("Bend Compliance", &cachedBendCompliance, 0.0005f, 0.0f, 1.0f, "%.6f"))
        {
            cachedBendCompliance = std::max(0.0f, cachedBendCompliance);
            changed              = true;
        }
        if (ImGui::DragFloat("Mass", &cachedMass, 0.05f, 0.001f, 10000.0f, "%.3f"))
        {
            cachedMass = std::max(0.001f, cachedMass);
            changed    = true;
        }
        if (ImGui::DragFloat("Damping", &cachedDamping, 0.01f, 0.0f, 10.0f, "%.2f"))
        {
            cachedDamping = std::max(0.0f, cachedDamping);
            changed       = true;
        }
        if (ImGui::DragFloat("Friction", &cachedFriction, 0.01f, 0.0f, 2.0f, "%.2f"))
        {
            cachedFriction = std::max(0.0f, cachedFriction);
            changed        = true;
        }
        if (ImGui::DragFloat("Restitution", &cachedRestitution, 0.01f, 0.0f, 1.0f, "%.2f"))
        {
            cachedRestitution = std::clamp(cachedRestitution, 0.0f, 1.0f);
            changed           = true;
        }
        if (ImGui::SliderInt("Solver Iterations", &cachedSolverIterations, 1, 50))
        {
            cachedSolverIterations = std::max(1, cachedSolverIterations);
            changed                = true;
        }

        if (changed)
        {
            dispatchUpdate();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Remove", ImVec2(90.0f, 0.0f)))
        {
            CADacomb::GUID bodyToDelete = currentBodyGuid;
            defer->defer(
              [this, bodyToDelete]()
              {
                  gatedDatabase->execute({
                    {      "type",           "RemoveAsset" },
                    {   "version",                       1 },
                    { "assetGuid", bodyToDelete.toString() }
                  });
              });
            currentBodyGuid = CADacomb::GUID();
            needsSync       = true;
        }

        ImGui::SameLine();
        if (ImGui::Button("Close", ImVec2(90.0f, 0.0f)))
        {
            close();
        }
    }
    ImGui::End();
}

void SoftBodyEditWindow::dispatchUpdate()
{
    CADacomb::GUID bodyToUpdate      = currentBodyGuid;
    std::string    updatedMode       = cachedMode;
    double         updatedMass       = static_cast<double>(cachedMass);
    double         updatedPressure   = static_cast<double>(cachedPressure);
    double         updatedEdgeComp   = static_cast<double>(cachedEdgeCompliance);
    double         updatedBendComp   = static_cast<double>(cachedBendCompliance);
    double         updatedVolComp    = static_cast<double>(cachedVolumeCompliance);
    int            updatedIntRes     = cachedInternalResolution;
    double         updatedDamping    = static_cast<double>(cachedDamping);
    double         updatedFriction   = static_cast<double>(cachedFriction);
    double         updatedRest       = static_cast<double>(cachedRestitution);
    int            updatedIterations = cachedSolverIterations;

    defer->defer(
      [this,
       bodyToUpdate,
       updatedMode,
       updatedMass,
       updatedPressure,
       updatedEdgeComp,
       updatedBendComp,
       updatedVolComp,
       updatedIntRes,
       updatedDamping,
       updatedFriction,
       updatedRest,
       updatedIterations]()
      {
          gatedDatabase->execute({
            {               "type",        "UpdateSoftBody" },
            {            "version",                       1 },
            {              "asset", bodyToUpdate.toString() },
            {               "mode",             updatedMode },
            {               "mass",             updatedMass },
            {           "pressure",         updatedPressure },
            {     "edgeCompliance",         updatedEdgeComp },
            {     "bendCompliance",         updatedBendComp },
            {   "volumeCompliance",          updatedVolComp },
            { "internalResolution",           updatedIntRes },
            {            "damping",          updatedDamping },
            {           "friction",         updatedFriction },
            {        "restitution",             updatedRest },
            {   "solverIterations",       updatedIterations }
          });
      });
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SoftBodyEditWindow/TypeAndDescription")
{
    SoftBodyEditWindow window;
    CHECK(window.getType() == "SoftBodyEdit");
    CHECK(window.getDescription().find("Window: SoftBodyEdit") != std::string::npos);
    CHECK(window.getDescription().find("Mode:") != std::string::npos);
    CHECK(window.getDescription().find("Volume Compliance") != std::string::npos);
}
#endif
