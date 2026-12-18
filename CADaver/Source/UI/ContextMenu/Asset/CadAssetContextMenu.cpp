#include "UI/ContextMenu/Asset/CadAssetContextMenu.h"

#include "Core/Execution/GatedDatabase.h"
#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Conversion/Cad/CadToStlConversionModal.h"
#include "Windows/Conversion/Cad/CadToSvoConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

CadAssetContextMenu::CadAssetContextMenu() {}

CadAssetContextMenu::~CadAssetContextMenu() {}

void CadAssetContextMenu::render(GatedDatabase& gatedDatabase, Windows& windows, const CADacomb::GUID& assetGuid)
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

    if (ImGui::BeginMenu("Converter"))
    {
        if (ImGui::MenuItem("STL..."))
        {
            windows.open("CadToStlConversion");
            auto modal = std::dynamic_pointer_cast<CadToStlConversionModal>(windows.get("CadToStlConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("SVO..."))
        {
            windows.open("CadToSvoConversion");
            auto modal = std::dynamic_pointer_cast<CadToSvoConversionModal>(windows.get("CadToSvoConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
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
}
