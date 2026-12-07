#pragma once

#include "Windows/ProjectExplorer/PortTag/LinkPortTag.h"

// PortTag specialization for JointLimit ports providing JointLimit creation action.
class JointLimitPortTag : public LinkPortTag
{
  public:
    JointLimitPortTag();
    virtual ~JointLimitPortTag();

    bool hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const override;
    void renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const override;
};
