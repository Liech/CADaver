#include "UI/ContextMenu/SubObject/CadFaceSubObjectContextMenu.h"

#include "Database/Selection/CadFaceSubObjectSelection.h"
#include "UI/Gizmo/CadExtrudeGizmoController.h"

#include <imgui.h>

#include <set>
#include <string>

CadFaceSubObjectContextMenu::CadFaceSubObjectContextMenu() {}

CadFaceSubObjectContextMenu::~CadFaceSubObjectContextMenu() {}

void CadFaceSubObjectContextMenu::render(GatedDatabase&, Windows&, const CADacomb::GUID& assetGuid, const SubObjectSelection& subObject, CadExtrudeGizmoController& extrudeGizmoController)
{
    const auto* cadFaceSub = dynamic_cast<const CadFaceSubObjectSelection*>(&subObject);
    if (!cadFaceSub || cadFaceSub->isEmpty())
    {
        return;
    }

    std::set<size_t> faceIndices = cadFaceSub->getIndices();
    std::string      label       = (faceIndices.size() == 1) ? "Extrude Face" : ("Extrude (" + std::to_string(faceIndices.size()) + " Faces)");

    if (ImGui::MenuItem(label.c_str()))
    {
        extrudeGizmoController.activate(assetGuid, faceIndices);
    }
}
