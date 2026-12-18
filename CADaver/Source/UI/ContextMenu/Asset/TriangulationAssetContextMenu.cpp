#include "UI/ContextMenu/Asset/TriangulationAssetContextMenu.h"

#include "Windows/Geometry/CalculateConnectedComponentsWindow.h"
#include "Windows/Geometry/ClusterByNormalWindow.h"
#include "Windows/Geometry/SimplifyMeshWindow.h"

#include "Core/Execution/GatedDatabase.h"
#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Asset/SoftBodyEditWindow.h"
#include "Windows/Conversion/Cad/ConvertClusteringToCadWindow.h"
#include "Windows/Conversion/Cad/ConvertStlToCadWindow.h"
#include "Windows/Conversion/Svo/StlToSvoConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

TriangulationAssetContextMenu::TriangulationAssetContextMenu() {}

TriangulationAssetContextMenu::~TriangulationAssetContextMenu() {}

void TriangulationAssetContextMenu::render(GatedDatabase& gatedDatabase, Windows& windows, const CADacomb::GUID& assetGuid)
{
    if (ImGui::MenuItem("Save..."))
    {
        windows.open("SaveAsset");
        auto window = std::dynamic_pointer_cast<SaveAssetWindow>(windows.get("SaveAsset"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
        }
    }

    if (ImGui::MenuItem("Simplify Mesh..."))
    {
        windows.open("SimplifyMesh");
        auto window = std::dynamic_pointer_cast<SimplifyMeshWindow>(windows.get("SimplifyMesh"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
        }
    }

    if (ImGui::BeginMenu("Converter"))
    {
        if (ImGui::MenuItem("SVO..."))
        {
            windows.open("StlToSvoConversion");
            auto modal = std::dynamic_pointer_cast<StlToSvoConversionModal>(windows.get("StlToSvoConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("CAD (from Clustering)..."))
        {
            windows.open("ConvertClusteringToCad");
            auto window = std::dynamic_pointer_cast<ConvertClusteringToCadWindow>(windows.get("ConvertClusteringToCad"));
            if (window)
            {
                window->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("CAD (Naive)..."))
        {
            windows.open("ConvertStlToCad");
            auto window = std::dynamic_pointer_cast<ConvertStlToCadWindow>(windows.get("ConvertStlToCad"));
            if (window)
            {
                window->setTargetAsset(assetGuid);
            }
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Clustering"))
    {
        if (ImGui::MenuItem("Calculate Connected Components..."))
        {
            windows.open("CalculateConnectedComponents");
            auto window = std::dynamic_pointer_cast<CalculateConnectedComponentsWindow>(windows.get("CalculateConnectedComponents"));
            if (window)
            {
                window->setTargetAsset(assetGuid);
            }
        }

        if (ImGui::MenuItem("Cluster by Normal..."))
        {
            windows.open("ClusterByNormal");
            auto window = std::dynamic_pointer_cast<ClusterByNormalWindow>(windows.get("ClusterByNormal"));
            if (window)
            {
                window->setTargetAsset(assetGuid);
            }
        }
        ImGui::EndMenu();
    }

    if (ImGui::MenuItem("Add RigidBody..."))
    {
        nlohmann::json result = gatedDatabase
                                  .execute({
                                    {     "type",    "CreateRigidBody" },
                                    {  "version",                    1 },
                                    {     "name",          "RigidBody" },
                                    { "isStatic",                false },
                                    {   "target", assetGuid.toString() }
        })
                                  .toJson();
        if (result.at("type").get<std::string>() == "CreateRigidBody")
        {
            windows.open("RigidBodyEdit");
            auto editWindow = std::dynamic_pointer_cast<RigidBodyEditWindow>(windows.get("RigidBodyEdit"));
            if (editWindow)
            {
                editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
            }
        }
    }

    if (ImGui::MenuItem("Add SoftBody..."))
    {
        nlohmann::json result = gatedDatabase
                                  .execute({
                                    {               "type",     "CreateSoftBody" },
                                    {            "version",                    1 },
                                    {               "name",           "SoftBody" },
                                    {               "mode",         "Volumetric" },
                                    {               "mass",                  1.0 },
                                    {           "pressure",               2000.0 },
                                    {     "edgeCompliance",               0.0001 },
                                    {     "bendCompliance",                0.001 },
                                    {   "volumeCompliance",               0.0002 },
                                    { "internalResolution",                    5 },
                                    {            "damping",                 0.25 },
                                    {           "friction",                  0.4 },
                                    {        "restitution",                  0.0 },
                                    {   "solverIterations",                   12 },
                                    {             "target", assetGuid.toString() }
        })
                                  .toJson();
        if (result.at("type").get<std::string>() == "CreateSoftBody")
        {
            windows.open("SoftBodyEdit");
            auto editWindow = std::dynamic_pointer_cast<SoftBodyEditWindow>(windows.get("SoftBodyEdit"));
            if (editWindow)
            {
                editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
            }
        }
    }
}
