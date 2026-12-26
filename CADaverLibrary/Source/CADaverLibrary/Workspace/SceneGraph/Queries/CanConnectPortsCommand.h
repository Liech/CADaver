#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Core/Execution/Command.h"

// Command to check whether a PortConnection between two ports is valid in the SceneGraph.
class CanConnectPortsCommand : public Command
{
  public:
    CanConnectPortsCommand();
    virtual ~CanConnectPortsCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::SceneGraph::ConnectionMode mode = CADacomb::SceneGraph::ConnectionMode::Attach;
    CADacomb::GUID                       parent;
    CADacomb::GUID                       parentPort;
    CADacomb::GUID                       child;
    CADacomb::GUID                       childPort;
};
