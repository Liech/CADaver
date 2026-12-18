#pragma once

#include "Snapshot/ProjectSnapshotCache.h"

#include <map>
#include <memory>
#include <set>
#include <string>

class Defer;
class GatedDatabase;
class Window;

// Container managing active Window instances by type name.
class Windows
{
  public:
    Windows();
    virtual ~Windows();

    void setInput(GatedDatabase& gatedDatabaseInput, Defer& deferInput);

    void                    open(const std::string& type);
    void                    remove(const std::string& type);
    std::shared_ptr<Window> get(const std::string& type) const;

    void render();

    ProjectSnapshotCache&  getSnapshotCache();
    const ProjectSnapshot& getProjectSnapshot() const;

    std::set<std::string> getOpen() const;

  private:
    std::map<std::string, std::shared_ptr<Window>> windowMap;
    ProjectSnapshotCache                           snapshotCache;
    GatedDatabase*                                 gatedDatabase = nullptr;
    Defer*                                         defer         = nullptr;
};
