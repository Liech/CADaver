#pragma once

#include "CADaverClient/Diagnostics/CommandRateCounter.h"
#include "CADaverClient/Execution/ClientCommandRouter.h"
#include "CADaverClient/Execution/Defer.h"
#include "CADaverClient/Execution/FrameCommandQueue.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "CADaverClient/Workspace/Workspace.h"
#include "Core/Execution/GatedDatabase.h"

// Owns the headless frontend client session state shared across UI and rendering modules.
class CadaverClient
{
  public:
    CadaverClient();
    virtual ~CadaverClient();

    void   updateCommandRate();
    double getCommandsPerSecond() const;

    Defer&       getDefer();
    const Defer& getDefer() const;

    FrameCommandQueue&       getCommandQueue();
    const FrameCommandQueue& getCommandQueue() const;

    GatedDatabase&       getGatedDatabase();
    const GatedDatabase& getGatedDatabase() const;

    Workspace&       getWorkspace();
    const Workspace& getWorkspace() const;

    ClientCommandRouter&       getCommandRouter();
    const ClientCommandRouter& getCommandRouter() const;

    UndoStack&       getUndoStack();
    const UndoStack& getUndoStack() const;

  private:
    Defer               defer;
    FrameCommandQueue   commandQueue;
    GatedDatabase       gatedDatabase;
    Workspace           workspace;
    ClientCommandRouter commandRouter;
    UndoStack           undoStack;
    CommandRateCounter  commandRateCounter;
};
