#pragma once

#include "Polyglot/Node.h"

#include <string>

class GatedDatabase;
class Workspace;

// Routes client commands between local Workspace state and the shared GatedDatabase document.
class ClientCommandRouter
{
  public:
    ClientCommandRouter(GatedDatabase& gatedDatabase, Workspace& workspace);
    virtual ~ClientCommandRouter();

    static bool isWorkspaceCommand(const std::string& type);

    Polyglot::Node execute(const Polyglot::Node& command);

  private:
    GatedDatabase& gatedDatabase;
    Workspace&     workspace;
};
