#pragma once

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"

#include <cstddef>
#include <imgui.h>
#include <memory>
#include <string>

namespace CADacomb::SceneGraph
{
    class Port;
}

class GatedDatabase;
class ProjectSnapshot;
class Windows;

// Base class defining UI presentation, metadata, tooltips, and context menu behavior of a SceneGraph port.
class PortTag
{
  public:
    PortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~PortTag();

    virtual bool                                 isAttachPort() const       = 0;
    virtual CADacomb::SceneGraph::ConnectionMode getConnectionMode() const  = 0;
    virtual std::string                          getModeLabel() const       = 0;
    virtual size_t                               getConnectionLimit() const = 0;
    virtual std::string                          getIconName() const        = 0;
    virtual std::string                          getDescription() const     = 0;
    virtual ImU32                                getColor() const;
    size_t                                       getConnections() const;

    virtual void render() const                            = 0;
    virtual void handleDragDrop() const                    = 0;
    virtual bool hasContextMenu() const                    = 0;
    virtual void renderContextMenu(Windows& windows) const = 0;

  protected:
    GatedDatabase&         getGatedDatabase() const;
    const ProjectSnapshot& getSnapshot() const;
    static ImU32           getColorFromRegistry(const std::string& portType);

  private:
    std::shared_ptr<CADacomb::SceneGraph::Port> basePort;
    GatedDatabase&                              gatedDatabase;
    const ProjectSnapshot&                      snapshot;
};
