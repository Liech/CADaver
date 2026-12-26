#pragma once

#include "Core/Execution/Command.h"

// Command to query the complete SceneGraph structure including root, nodes, ports, and connections.
class GetSceneGraphCommand : public Command
{
  public:
    GetSceneGraphCommand();
    virtual ~GetSceneGraphCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual Polyglot::Node execute(Database& database) override;
};
