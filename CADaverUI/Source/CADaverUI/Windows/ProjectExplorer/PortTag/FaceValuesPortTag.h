#pragma once

#include "Windows/ProjectExplorer/PortTag/LinkPortTag.h"

// PortTag specialization for FaceValues ports providing connected-component and normal-clustering actions.
class FaceValuesPortTag : public LinkPortTag
{
  public:
    FaceValuesPortTag();
    virtual ~FaceValuesPortTag();

    bool hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const override;
    void renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const override;
};
