#pragma once

#include "Windows/ProjectExplorer/PortTag/LinkPortTag.h"

// PortTag specialization for Physics ports providing RigidBody and SoftBody creation actions.
class PhysicsPortTag : public LinkPortTag
{
  public:
    PhysicsPortTag();
    virtual ~PhysicsPortTag();

    bool hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const override;
    void renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const override;
};
