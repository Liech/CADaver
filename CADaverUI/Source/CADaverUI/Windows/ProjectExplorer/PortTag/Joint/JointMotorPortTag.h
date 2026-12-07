#pragma once

#include "Windows/ProjectExplorer/PortTag/LinkPortTag.h"

// PortTag specialization for JointMotor ports providing JointMotor creation action.
class JointMotorPortTag : public LinkPortTag
{
  public:
    JointMotorPortTag();
    virtual ~JointMotorPortTag();

    bool hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const override;
    void renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const override;
};
