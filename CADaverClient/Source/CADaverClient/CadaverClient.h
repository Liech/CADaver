#pragma once

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "CADaverClient/Diagnostics/CommandRateCounter.h"
#include "CADaverClient/Snapshot/ProjectSnapshotCache.h"

class ProjectSnapshot;

// Owns the headless frontend client session state shared across UI and rendering modules.
class CadaverClient
{
  public:
    CadaverClient();
    virtual ~CadaverClient();

    void   refreshSnapshot();
    void   updateCommandRate();
    double getCommandsPerSecond() const;

    Defer&       getDefer();
    const Defer& getDefer() const;

    GatedDatabase&       getGatedDatabase();
    const GatedDatabase& getGatedDatabase() const;

    UndoStack&       getUndoStack();
    const UndoStack& getUndoStack() const;

    ProjectSnapshotCache&       getSnapshotCache();
    const ProjectSnapshotCache& getSnapshotCache() const;

    const ProjectSnapshot& getProjectSnapshot() const;

  private:
    Defer                defer;
    GatedDatabase        gatedDatabase;
    UndoStack            undoStack;
    ProjectSnapshotCache snapshotCache;
    CommandRateCounter   commandRateCounter;
};
