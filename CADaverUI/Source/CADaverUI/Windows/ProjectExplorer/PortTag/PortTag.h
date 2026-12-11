#pragma once

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"

#include <cstddef>
#include <imgui.h>
#include <string>

class GatedDatabase;
class Windows;

// Pure interface defining UI presentation, metadata, tooltips, and context menu behavior of a SceneGraph port.
class PortTag
{
  public:
    PortTag();
    virtual ~PortTag();

    virtual bool                                 isAttachPort() const       = 0;
    virtual CADacomb::SceneGraph::ConnectionMode getConnectionMode() const  = 0;
    virtual std::string                          getModeLabel() const       = 0;
    virtual size_t                               getConnectionLimit() const = 0;
    virtual std::string                          getIconName() const        = 0;
    virtual std::string                          getDescription() const     = 0;
    virtual ImU32                                getColor() const;

    virtual void render() const                                                          = 0;
    virtual void handleDragDrop(GatedDatabase& gatedDatabase) const                      = 0;
    virtual bool hasContextMenu() const                                                  = 0;
    virtual void renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const = 0;

  protected:
    static ImU32 getColorFromRegistry(const std::string& portType);
};
