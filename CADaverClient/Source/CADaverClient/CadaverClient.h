#pragma once

#include "CADaverClient/Diagnostics/CommandRateCounter.h"
#include "CADaverClient/Execution/Defer.h"
#include "CADaverClient/Execution/FrameCommandQueue.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "CADaverClient/Snapshot/ProjectSnapshotCache.h"
#include "Core/Execution/GatedDatabase.h"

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

    FrameCommandQueue&       getCommandQueue();
    const FrameCommandQueue& getCommandQueue() const;

    GatedDatabase&       getGatedDatabase();
    const GatedDatabase& getGatedDatabase() const;

    UndoStack&       getUndoStack();
    const UndoStack& getUndoStack() const;

    ProjectSnapshotCache&       getSnapshotCache();
    const ProjectSnapshotCache& getSnapshotCache() const;

    const ProjectSnapshot& getProjectSnapshot() const;

  private:
    Defer                defer;
    FrameCommandQueue    commandQueue;
    GatedDatabase        gatedDatabase;
    UndoStack            undoStack;
    ProjectSnapshotCache snapshotCache;
    CommandRateCounter   commandRateCounter;
};
