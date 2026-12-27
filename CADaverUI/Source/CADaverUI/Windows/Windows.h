#pragma once

#include <map>
#include <memory>
#include <set>
#include <string>

class Defer;
class FrameCommandQueue;
class GatedDatabase;
class ProjectReadView;
class ProjectSnapshot;
class ProjectSnapshotCache;
class Window;

// Container managing active Window instances by type name.
class Windows
{
  public:
    Windows();
    virtual ~Windows();

    void setInput(GatedDatabase& gatedDatabaseInput, Defer& deferInput);
    void setCommandQueue(FrameCommandQueue& commandQueueInput);
    void setSnapshotCache(ProjectSnapshotCache& snapshotCacheInput);

    void                    open(const std::string& type);
    void                    remove(const std::string& type);
    std::shared_ptr<Window> get(const std::string& type) const;

    void render();

    const ProjectSnapshot& getProjectSnapshot() const;
    const ProjectReadView* getReadView() const;
    FrameCommandQueue*     getCommandQueue() const;

    std::set<std::string> getOpen() const;

  private:
    std::map<std::string, std::shared_ptr<Window>> windowMap;
    ProjectSnapshotCache*                          snapshotCache  = nullptr;
    GatedDatabase*                                 gatedDatabase  = nullptr;
    Defer*                                         defer          = nullptr;
    FrameCommandQueue*                             commandQueue   = nullptr;
    const ProjectReadView*                         activeReadView = nullptr;
};
