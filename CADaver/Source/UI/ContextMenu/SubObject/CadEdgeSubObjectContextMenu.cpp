#include "UI/ContextMenu/SubObject/CadEdgeSubObjectContextMenu.h"

#include "Geometry/Cad/CadEdgeSubObjectSelection.h"
#include "Polyglot/Node.h"
#include "Windows/Windows.h"

#include <imgui.h>

#include <nlohmann/json.hpp>
#include <set>

CadEdgeSubObjectContextMenu::CadEdgeSubObjectContextMenu() {}

CadEdgeSubObjectContextMenu::~CadEdgeSubObjectContextMenu() {}

void CadEdgeSubObjectContextMenu::render(GatedDatabase&, Windows& windows, const CADacomb::GUID& assetGuid, const SubObjectSelection& subObject, CadExtrudeGizmoController&)
{
    const auto* cadEdgeSub = dynamic_cast<const CadEdgeSubObjectSelection*>(&subObject);
    if (!cadEdgeSub || cadEdgeSub->getIds().size() != 1)
    {
        return;
    }

    if (ImGui::MenuItem("Split Edge (Midpoint)"))
    {
        long           edgeId = *cadEdgeSub->getIds().begin();
        Polyglot::Node command(nlohmann::json{
          {      "type",       "SplitCadEdge" },
          {   "version",                    1 },
          { "assetGuid", assetGuid.toString() },
          {    "edgeId",               edgeId },
          { "parameter",                  0.5 }
        });
        windows.enqueue(command);
    }
}
