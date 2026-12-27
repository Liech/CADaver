#pragma once

#include "Polyglot/Node.h"

#include <map>
#include <memory>
#include <set>
#include <string>

class Defer;
class FrameCommandQueue;
class GatedDatabase;
class ProjectReadView;
class Window;

// Container managing active Window instances by type name.
class Windows
{
  public:
    Windows();
    virtual ~Windows();

    void setInput(GatedDatabase& gatedDatabaseInput, Defer& deferInput);
    void setCommandQueue(FrameCommandQueue& commandQueueInput);

    void                    open(const std::string& type);
    void                    remove(const std::string& type);
    std::shared_ptr<Window> get(const std::string& type) const;

    void render();

    const ProjectReadView* getReadView() const;
    FrameCommandQueue*     getCommandQueue() const;
    void                   enqueue(const Polyglot::Node& command) const;

    std::set<std::string> getOpen() const;

  private:
    std::map<std::string, std::shared_ptr<Window>> windowMap;
    GatedDatabase*                                 gatedDatabase  = nullptr;
    Defer*                                         defer          = nullptr;
    FrameCommandQueue*                             commandQueue   = nullptr;
    const ProjectReadView*                         activeReadView = nullptr;
};
