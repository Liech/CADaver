#pragma once

#include "UI/ContextMenu/SubObject/SubObjectContextMenu.h"

// Context menu actions for selected B-Rep vertices on a CadAsset.
class CadVertexSubObjectContextMenu final : public SubObjectContextMenu
{
  public:
    CadVertexSubObjectContextMenu();
    virtual ~CadVertexSubObjectContextMenu();

    virtual void render(GatedDatabase&             gatedDatabase,
                        Windows&                   windows,
                        const CADacomb::GUID&      assetGuid,
                        const SubObjectSelection&  subObject,
                        CadExtrudeGizmoController& extrudeGizmoController) override;
};
