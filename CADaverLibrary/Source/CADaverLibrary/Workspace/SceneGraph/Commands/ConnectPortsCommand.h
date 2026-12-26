#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "Core/Execution/Command.h"

#include <glm/glm.hpp>
#include <vector>

// Command to create a PortConnection between a parent port and a child port in the SceneGraph.
class ConnectPortsCommand : public Command
{
  public:
    ConnectPortsCommand();
    virtual ~ConnectPortsCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    CADacomb::SceneGraph::ConnectionMode mode = CADacomb::SceneGraph::ConnectionMode::Attach;
    CADacomb::GUID                       parent;
    CADacomb::GUID                       parentPort;
    std::vector<double>                  parentParameters;
    CADacomb::GUID                       child;
    CADacomb::GUID                       childPort;
    std::vector<double>                  childParameters;
    glm::dmat4                           localOffset            = glm::dmat4(1.0);
    bool                                 preserveWorldTransform = false;
    CADacomb::SceneGraph::PortConnection createdConnection;
    CADacomb::SceneGraph::PortConnection previousAttachment;
    bool                                 hasPreviousAttachment = false;
};
