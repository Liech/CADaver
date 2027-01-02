#include "UI/ContextMenu/AssetContextMenuRenderer.h"

#include "CADaverClient/Workspace/Selection.h"
#include "CADaverClient/Workspace/Workspace.h"
#include "Core/Execution/GatedDatabase.h"
#include "UI/Cad/CadEditController.h"
#include "UI/ContextMenu/SubObject/SubObjectContextMenu.h"
#include "UI/ContextMenu/SubObject/SubObjectContextMenuFactory.h"
#include "UI/Gizmo/AssetGizmoController.h"
#include "UI/Gizmo/CadExtrudeGizmoController.h"
#include "UI/Gizmo/CurvePointGizmoController.h"
#include "Windows/Asset/TextNoteEditWindow.h"
#include "Windows/ProjectExplorer/Cards/AssetCard.h"
#include "Windows/ProjectExplorer/Cards/AssetCardFactory.h"
#include "Windows/Windows.h"
#include "Workspace/Selection/SubObjectSelection.h"
#include "Workspace/Selection/SubObjectSelectionFactory.h"

#include <imgui.h>

AssetContextMenuRenderer::AssetContextMenuRenderer()
  : cardFactory(std::make_unique<AssetCardFactory>())
  , subObjectFactory(std::make_unique<SubObjectContextMenuFactory>())
{
}

AssetContextMenuRenderer::~AssetContextMenuRenderer() {}

void AssetContextMenuRenderer::renderPopup(GatedDatabase&             gatedDatabase,
                                           Windows&                   windows,
                                           const CADacomb::GUID&      assetGuid,
                                           const CADacomb::GUID&      contextRegionGuid,
                                           const std::string&         assetType,
                                           const std::string&         popupId,
                                           AssetGizmoController&      gizmoController,
                                           CadEditController&         cadEditController,
                                           CadExtrudeGizmoController& extrudeGizmoController,
                                           CurvePointGizmoController& curvePointGizmoController,
                                           const glm::dvec3&          hitPoint)
{
    if (ImGui::BeginPopup(popupId.c_str()))
    {
        renderMenuContents(gatedDatabase, windows, assetGuid, contextRegionGuid, assetType, &gizmoController, cadEditController, extrudeGizmoController, curvePointGizmoController, hitPoint);
        ImGui::EndPopup();
    }
}

void AssetContextMenuRenderer::renderMenuContents(GatedDatabase&             gatedDatabase,
                                                  Windows&                   windows,
                                                  const CADacomb::GUID&      assetGuid,
                                                  const CADacomb::GUID&      contextRegionGuid,
                                                  const std::string&         assetType,
                                                  AssetGizmoController*      gizmoController,
                                                  CadEditController&         cadEditController,
                                                  CadExtrudeGizmoController& extrudeGizmoController,
                                                  CurvePointGizmoController& curvePointGizmoController,
                                                  const glm::dvec3&          hitPoint)
{
    if (gizmoController)
    {
        if (ImGui::MenuItem("Move"))
        {
            extrudeGizmoController.deactivate();
            curvePointGizmoController.deactivate();
            gizmoController->activate(assetGuid, contextRegionGuid, hitPoint, GizmoMode::Translate);
        }
        ImGui::Separator();
    }

    bool renderedSubObjectMenu = false;
    if (const SelectionEntry* entry = windows.getWorkspace()->getSelection().findEntry(assetGuid, contextRegionGuid))
    {
        for (const std::shared_ptr<const SubObjectSelection>& subObj : entry->getSubObjects())
        {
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

    std::unique_ptr<AssetCard> card = cardFactory->getCard(assetType, assetGuid, gatedDatabase);
    if (card)
    {
        card->setContextRegion(contextRegionGuid);
        card->renderContextMenuItems(gatedDatabase, windows);
    }

    if (assetType == "Cad" && ImGui::MenuItem("Edit CAD"))
    {
        extrudeGizmoController.deactivate();
        if (gizmoController)
        {
            gizmoController->deactivate();
        }
        curvePointGizmoController.deactivate();
        cadEditController.activate(assetGuid);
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
        CADacomb::GUID newGuid = CADacomb::GUID::random();
        windows.enqueue({
          {      "type",     "CreateTextNote" },
          {   "version",                    1 },
          { "assetGuid",   newGuid.toString() },
          {      "name",               "Note" },
          {      "text",                   "" },
          {    "parent", assetGuid.toString() }
        });
        windows.open("TextNoteEdit");
        auto editWindow = std::dynamic_pointer_cast<TextNoteEditWindow>(windows.get("TextNoteEdit"));
        if (editWindow)
        {
            editWindow->setTarget(newGuid);
        }
    }

    ImGui::Separator();
    if (ImGui::MenuItem("Remove Asset"))
    {
        windows.enqueue({
          {      "type",        "RemoveAsset" },
          {   "version",                    1 },
          { "assetGuid", assetGuid.toString() }
        });
    }
}
