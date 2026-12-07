#pragma once

#include "Windows/ProjectExplorer/PortTag/LinkPortTag.h"

// PortTag specialization for JointBreak ports providing JointBreak creation action.
class JointBreakPortTag : public LinkPortTag
{
  public:
    JointBreakPortTag();
    virtual ~JointBreakPortTag();

    bool hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const override;
    void renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const override;
};
