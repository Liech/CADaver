#include "UI/ContextMenu/SubObject/CadVertexSubObjectContextMenu.h"

#include "Geometry/Cad/CadVertexSubObjectSelection.h"
#include "Polyglot/Node.h"
#include "Windows/Windows.h"

#include <imgui.h>

#include <nlohmann/json.hpp>
#include <set>

CadVertexSubObjectContextMenu::CadVertexSubObjectContextMenu() {}

CadVertexSubObjectContextMenu::~CadVertexSubObjectContextMenu() {}

void CadVertexSubObjectContextMenu::render(GatedDatabase&, Windows& windows, const CADacomb::GUID& assetGuid, const SubObjectSelection& subObject, CadExtrudeGizmoController&)
{
    const auto* cadVertexSub = dynamic_cast<const CadVertexSubObjectSelection*>(&subObject);
    if (!cadVertexSub || cadVertexSub->getIds().size() != 2)
    {
        return;
    }

    if (ImGui::MenuItem("Connect Vertices (Split Face)"))
    {
        std::set<long> ids       = cadVertexSub->getIds();
        auto           it        = ids.begin();
        long           vertexIdA = *it;
        it++;
        long           vertexIdB = *it;
        Polyglot::Node command(nlohmann::json{
          {      "type",       "SplitCadFace" },
          {   "version",                    1 },
          { "assetGuid", assetGuid.toString() },
          {    "faceId",                    0 },
          { "vertexIdA",            vertexIdA },
          { "vertexIdB",            vertexIdB }
        });
        windows.enqueue(command);
    }
}
