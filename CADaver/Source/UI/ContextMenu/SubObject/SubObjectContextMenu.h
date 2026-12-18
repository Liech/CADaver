#pragma once

#include "CADacomb/Core/Util/GUID.h"

class CadExtrudeGizmoController;
class GatedDatabase;
class SubObjectSelection;
class Windows;

// Abstract base class for sub-object context menus rendered in the viewport popup.
class SubObjectContextMenu
{
  public:
    SubObjectContextMenu();
    virtual ~SubObjectContextMenu();

    virtual void render(GatedDatabase& gatedDatabase, Windows& windows, const CADacomb::GUID& assetGuid, const SubObjectSelection& subObject, CadExtrudeGizmoController& extrudeGizmoController) = 0;
};
