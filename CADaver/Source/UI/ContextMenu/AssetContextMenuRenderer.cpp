#include "UI/ContextMenu/AssetContextMenuRenderer.h"

#include "Database/Selection/SubObjectSelection.h"
#include "Database/Selection/SubObjectSelectionFactory.h"
#include "Execution/GatedDatabase.h"
#include "UI/ContextMenu/AssetContextMenu.h"
#include "UI/ContextMenu/AssetContextMenuFactory.h"
#include "UI/ContextMenu/SubObject/SubObjectContextMenu.h"
#include "UI/ContextMenu/SubObject/SubObjectContextMenuFactory.h"
#include "UI/Gizmo/AssetGizmoController.h"
#include "UI/Gizmo/CadExtrudeGizmoController.h"
#include "UI/Gizmo/CurvePointGizmoController.h"
#include "Windows/Asset/TextNoteEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>

AssetContextMenuRenderer::AssetContextMenuRenderer()
  : factory(std::make_unique<AssetContextMenuFactory>())
  , subObjectFactory(std::make_unique<SubObjectContextMenuFactory>())
{
}

AssetContextMenuRenderer::~AssetContextMenuRenderer() {}

void AssetContextMenuRenderer::renderPopup(GatedDatabase&             gatedDatabase,
                                           Windows&                   windows,
                                           const CADacomb::GUID&      assetGuid,
                                           const std::string&         assetType,
                                           const std::string&         popupId,
                                           AssetGizmoController&      gizmoController,
                                           CadExtrudeGizmoController& extrudeGizmoController,
                                           CurvePointGizmoController& curvePointGizmoController,
                                           const glm::dvec3&          hitPoint)
{
    if (ImGui::BeginPopup(popupId.c_str()))
    {
        renderMenuContents(gatedDatabase, windows, assetGuid, assetType, &gizmoController, extrudeGizmoController, curvePointGizmoController, hitPoint);
        ImGui::EndPopup();
    }
}

void AssetContextMenuRenderer::renderMenuContents(GatedDatabase&             gatedDatabase,
                                                  Windows&                   windows,
                                                  const CADacomb::GUID&      assetGuid,
                                                  const std::string&         assetType,
                                                  AssetGizmoController*      gizmoController,
                                                  CadExtrudeGizmoController& extrudeGizmoController,
                                                  CurvePointGizmoController& curvePointGizmoController,
                                                  const glm::dvec3&          hitPoint)
{
    nlohmann::json selJson = gatedDatabase
                               .execute({
                                 {      "type",  "GetAssetSelection" },
                                 {   "version",                    1 },
                                 { "assetGuid", assetGuid.toString() }
    })
                               .toJson();

    bool renderedSubObjectMenu = false;
    if (selJson.value("type", "") == "GetAssetSelection")
    {
        for (const auto& subObjJson : selJson.at("selection").at("subObjects"))
        {
            auto subObj = SubObjectSelectionFactory::fromJson(subObjJson);
            if (!subObj || subObj->isEmpty())
            {
                continue;
            }
            auto subMenu = subObjectFactory->create(subObj->getType());
            if (subMenu)
            {
                subMenu->render(gatedDatabase, windows, assetGuid, *subObj, extrudeGizmoController);
                if (extrudeGizmoController.isActive())
                {
                    if (gizmoController)
                    {
                        gizmoController->deactivate();
                    }
                    curvePointGizmoController.deactivate();
                }
                renderedSubObjectMenu = true;
            }
        }
    }

    if (renderedSubObjectMenu)
    {
        ImGui::Separator();
    }

    auto menu = factory->create(assetType);
    if (menu)
    {
        menu->render(gatedDatabase, windows, assetGuid);
    }

    if (assetType == "Curve" && ImGui::MenuItem("Edit Points"))
    {
        extrudeGizmoController.deactivate();
        if (gizmoController)
        {
            gizmoController->deactivate();
        }
        curvePointGizmoController.activate(assetGuid);
    }

    if (gizmoController && ImGui::BeginMenu("Move"))
    {
        if (ImGui::MenuItem("Translate"))
        {
            extrudeGizmoController.deactivate();
            curvePointGizmoController.deactivate();
            gizmoController->activate(assetGuid, hitPoint, GizmoMode::Translate);
        }
        if (ImGui::MenuItem("Rotate"))
        {
            extrudeGizmoController.deactivate();
            curvePointGizmoController.deactivate();
            gizmoController->activate(assetGuid, hitPoint, GizmoMode::Rotate);
        }
        if (ImGui::MenuItem("Scale"))
        {
            extrudeGizmoController.deactivate();
            curvePointGizmoController.deactivate();
            gizmoController->activate(assetGuid, hitPoint, GizmoMode::Scale);
        }
        ImGui::EndMenu();
    }

    if (assetType == "TextNote" && ImGui::MenuItem("Edit Note..."))
    {
        windows.open("TextNoteEdit");
        auto editWindow = std::dynamic_pointer_cast<TextNoteEditWindow>(windows.get("TextNoteEdit"));
        if (editWindow)
        {
            editWindow->setTarget(assetGuid);
        }
    }

    if (ImGui::MenuItem("Add Note..."))
    {
        nlohmann::json result = gatedDatabase
                                  .execute({
                                    {    "type",     "CreateTextNote" },
                                    { "version",                    1 },
                                    {    "name",               "Note" },
                                    {    "text",                   "" },
                                    {  "parent", assetGuid.toString() }
        })
                                  .toJson();
        if (result.at("type").get<std::string>() == "CreateTextNote")
        {
            windows.open("TextNoteEdit");
            auto editWindow = std::dynamic_pointer_cast<TextNoteEditWindow>(windows.get("TextNoteEdit"));
            if (editWindow)
            {
                editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
            }
        }
    }

    ImGui::Separator();
    if (ImGui::MenuItem("Remove Asset"))
    {
        gatedDatabase.execute({
          {      "type",        "RemoveAsset" },
          {   "version",                    1 },
          { "assetGuid", assetGuid.toString() }
        });
    }
}
