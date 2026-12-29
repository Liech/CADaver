#pragma once

#include "Polyglot/Node.h"

#include <future>
#include <map>
#include <memory>
#include <set>
#include <string>

class CadaverClient;
class CommandSequencer;
class Defer;
class FrameCommandQueue;
class GatedDatabase;
class ProjectReadView;
class Window;
class Workspace;

// Container managing active Window instances by type name.
class Windows final
{
  public:
    Windows();
    virtual ~Windows();

    void setInput(GatedDatabase& gatedDatabaseInput, Defer& deferInput);
    void setClient(CadaverClient& clientInput);
    void setCommandQueue(FrameCommandQueue& commandQueueInput);
    void setWorkspace(Workspace& workspaceInput);

    void                    open(const std::string& type);
    void                    remove(const std::string& type);
    std::shared_ptr<Window> get(const std::string& type) const;

    void render();

    const ProjectReadView* getReadView() const;
    CadaverClient*         getClient() const;
    CommandSequencer*      getSequencer() const;
    FrameCommandQueue*     getCommandQueue() const;
    Workspace*             getWorkspace() const;
    void                   enqueue(const Polyglot::Node& command) const;
    std::future<void>      executeAsync(const Polyglot::Node& command) const;

    std::set<std::string> getOpen() const;

  private:
    std::map<std::string, std::shared_ptr<Window>> windowMap;
    CadaverClient*                                 client         = nullptr;
    GatedDatabase*                                 gatedDatabase  = nullptr;
    Defer*                                         defer          = nullptr;
    FrameCommandQueue*                             commandQueue   = nullptr;
    Workspace*                                     workspace      = nullptr;
    const ProjectReadView*                         activeReadView = nullptr;
};
