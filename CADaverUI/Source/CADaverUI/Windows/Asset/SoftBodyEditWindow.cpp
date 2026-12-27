#include "Windows/Asset/SoftBodyEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/SoftBody/SoftBodyResource.h"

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
    const ProjectReadView* readView = getReadView();
    if (!isOpen() || !readView)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(400.0f, 410.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("SoftBody"))
    {
        handleEscapeClose();

        std::vector<const SoftBodyResource*> bodies;
        for (const std::shared_ptr<const Asset>& asset : readView->getProject().getAssets())
        {
            if (!asset)
            {
                continue;
            }
            if (const auto* body = dynamic_cast<const SoftBodyResource*>(readView->tryGetAsset(asset->getId())))
            {
                bodies.push_back(body);
            }
        }

        if (bodies.empty())
        {
            ImGui::Spacing();
            ImGui::TextDisabled("No SoftBody resources in project.");
            ImGui::Spacing();

            if (ImGui::Button("New SoftBody", ImVec2(130.0f, 0.0f)))
            {
                deferCommand(
                  {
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
                },
                  [this](const Polyglot::Node& result)
                  {
                      nlohmann::json res = result.toJson();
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
            if (bodies[i]->getId() == currentBodyGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }

        if (activeIdx < 0)
        {
            activeIdx       = 0;
            currentBodyGuid = bodies[0]->getId();
            needsSync       = true;
        }

        const SoftBodyResource* activeBody  = bodies[static_cast<size_t>(activeIdx)];
        std::string             previewName = activeBody->getName();
        if (previewName.empty())
        {
            previewName = "SoftBody";
        }
        if (ImGui::BeginCombo("SoftBody", previewName.c_str()))
        {
            for (const SoftBodyResource* body : bodies)
            {
                const CADacomb::GUID& bodyGuid   = body->getId();
                const std::string&    bodyName   = body->getName();
                bool                  isSelected = (bodyGuid == currentBodyGuid);
                std::string           itemLabel  = (bodyName.empty() ? "SoftBody" : bodyName) + "##" + bodyGuid.toString();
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
            cachedMode               = SoftBodyResource::modeToString(activeBody->getMode());
            cachedMass               = static_cast<float>(activeBody->getMass());
            cachedPressure           = static_cast<float>(activeBody->getPressure());
            cachedEdgeCompliance     = static_cast<float>(activeBody->getEdgeCompliance());
            cachedBendCompliance     = static_cast<float>(activeBody->getBendCompliance());
            cachedVolumeCompliance   = static_cast<float>(activeBody->getVolumeCompliance());
            cachedInternalResolution = activeBody->getInternalResolution();
            cachedDamping            = static_cast<float>(activeBody->getDamping());
            cachedFriction           = static_cast<float>(activeBody->getFriction());
            cachedRestitution        = static_cast<float>(activeBody->getRestitution());
            cachedSolverIterations   = activeBody->getSolverIterations();
            needsSync                = false;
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
            enqueueCommand({
              {      "type",              "RemoveAsset" },
              {   "version",                          1 },
              { "assetGuid", currentBodyGuid.toString() }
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
    enqueueCommand({
      {               "type",                            "UpdateSoftBody" },
      {            "version",                                           1 },
      {              "asset",                  currentBodyGuid.toString() },
      {               "mode",                                  cachedMode },
      {               "mass",             static_cast<double>(cachedMass) },
      {           "pressure",         static_cast<double>(cachedPressure) },
      {     "edgeCompliance",   static_cast<double>(cachedEdgeCompliance) },
      {     "bendCompliance",   static_cast<double>(cachedBendCompliance) },
      {   "volumeCompliance", static_cast<double>(cachedVolumeCompliance) },
      { "internalResolution",                    cachedInternalResolution },
      {            "damping",          static_cast<double>(cachedDamping) },
      {           "friction",         static_cast<double>(cachedFriction) },
      {        "restitution",      static_cast<double>(cachedRestitution) },
      {   "solverIterations",                      cachedSolverIterations }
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
