#pragma once

#include "UI/ContextMenu/SubObject/SubObjectContextMenu.h"

// Context menu actions for selected B-Rep faces on a CadAsset.
class CadFaceSubObjectContextMenu final : public SubObjectContextMenu
{
  public:
    CadFaceSubObjectContextMenu();
    virtual ~CadFaceSubObjectContextMenu();

    virtual void render(GatedDatabase&             gatedDatabase,
                        Windows&                   windows,
                        const CADacomb::GUID&      assetGuid,
                        const SubObjectSelection&  subObject,
                        CadExtrudeGizmoController& extrudeGizmoController) override;
};
