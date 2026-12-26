#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "Core/Execution/Command.h"

#include <vector>

namespace CADacomb::SceneGraph
{
    class SceneGraph;
}

// Command to connect a dragged SceneNode to a specific target port, resolving the compatible counterpart port and preserving world transform for Attach.
class ConnectNodeToPortCommand : public Command
{
  public:
    ConnectNodeToPortCommand();
    virtual ~ConnectNodeToPortCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& input) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    bool isAncestor(const CADacomb::SceneGraph::SceneGraph& graph, const CADacomb::GUID& potentialAncestorId, const CADacomb::GUID& nodeId) const;

    CADacomb::GUID                                    port;
    CADacomb::GUID                                    node;
    CADacomb::SceneGraph::ConnectionMode              mode = CADacomb::SceneGraph::ConnectionMode::Attach;
    CADacomb::SceneGraph::PortConnection              createdConnection;
    std::vector<CADacomb::SceneGraph::PortConnection> previousConnections;
    bool                                              executed = false;
};
