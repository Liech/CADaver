#pragma once

#include "CADacomb/Scene/SceneGraph/Port/PortColorRegistry.h"
#include "CADacomb/Scene/SceneGraph/Port/PortFactory.h"

// Configures CADacomb PortFactory and PortColorRegistry with CADaver-specific ports and Blender-standard colors.
class CadaverPorts
{
  public:
    CadaverPorts();
    virtual ~CadaverPorts();

    static CADacomb::SceneGraph::PortFactory       createPortFactory();
    static CADacomb::SceneGraph::PortColorRegistry createPortColorRegistry();
};
