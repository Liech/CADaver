#pragma once

#include "CADacomb/Core/Util/GUID.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>

class AssetContextMenuFactory;
class AssetGizmoController;
class CadExtrudeGizmoController;
class CurvePointGizmoController;
class GatedDatabase;
class SubObjectContextMenuFactory;
class Windows;

// Renders viewport asset context menus as named popups using AssetContextMenuFactory.
class AssetContextMenuRenderer final
{
  public:
    AssetContextMenuRenderer();
    virtual ~AssetContextMenuRenderer();

    void renderPopup(GatedDatabase&             gatedDatabase,
                     Windows&                   windows,
                     const CADacomb::GUID&      assetGuid,
                     const CADacomb::GUID&      contextRegionGuid,
                     const std::string&         assetType,
                     const std::string&         popupId,
                     AssetGizmoController&      gizmoController,
                     CadExtrudeGizmoController& extrudeGizmoController,
                     CurvePointGizmoController& curvePointGizmoController,
                     const glm::dvec3&          hitPoint);

  private:
    void renderMenuContents(GatedDatabase&             gatedDatabase,
                            Windows&                   windows,
                            const CADacomb::GUID&      assetGuid,
                            const CADacomb::GUID&      contextRegionGuid,
                            const std::string&         assetType,
                            AssetGizmoController*      gizmoController,
                            CadExtrudeGizmoController& extrudeGizmoController,
                            CurvePointGizmoController& curvePointGizmoController,
                            const glm::dvec3&          hitPoint);

    std::unique_ptr<AssetContextMenuFactory>     factory;
    std::unique_ptr<SubObjectContextMenuFactory> subObjectFactory;
};
