#pragma once

#include "UI/ContextMenu/SubObject/SubObjectContextMenu.h"

// Context menu actions for selected B-Rep edges on a CadAsset.
class CadEdgeSubObjectContextMenu final : public SubObjectContextMenu
{
  public:
    CadEdgeSubObjectContextMenu();
    virtual ~CadEdgeSubObjectContextMenu();

    virtual void render(GatedDatabase&             gatedDatabase,
                        Windows&                   windows,
                        const CADacomb::GUID&      assetGuid,
                        const SubObjectSelection&  subObject,
                        CadExtrudeGizmoController& extrudeGizmoController) override;
};
