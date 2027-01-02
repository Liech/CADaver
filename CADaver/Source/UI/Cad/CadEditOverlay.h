#pragma once

#include "UI/Cad/CadEditOverlayAction.h"

#include <cstddef>

// Compact viewport overlay dialog for direct B-Rep CAD editing actions.
class CadEditOverlay final
{
  public:
    CadEditOverlay();
    virtual ~CadEditOverlay();

    CadEditOverlayAction render(bool placePointActive, size_t selectedVertexCount, size_t selectedFaceCount);
};
