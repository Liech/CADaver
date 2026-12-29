#pragma once

#include "CADaverClient/CommandRateCounter.h"
#include "CADaverClient/Execution/CommandSequencer.h"
#include "CADaverClient/Execution/Defer.h"
#include "CADaverClient/Execution/FrameCommandQueue.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "CADaverClient/Workspace/Workspace.h"
#include "Core/Execution/GatedDatabase.h"

#include <memory>
#include <thread>

// Owns the headless frontend client session state shared across UI and rendering modules.
class CadaverClient final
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

    CommandSequencer&       getSequencer();
    const CommandSequencer& getSequencer() const;

    Workspace&       getWorkspace();
    const Workspace& getWorkspace() const;

    UndoStack&       getUndoStack();
    const UndoStack& getUndoStack() const;

  private:
    std::thread::id                   mainThreadId;
    Defer                             defer;
    FrameCommandQueue                 commandQueue;
    Workspace                         workspace;
    GatedDatabase                     gatedDatabase;
    std::unique_ptr<CommandSequencer> sequencer;
    UndoStack                         undoStack;
    CommandRateCounter                commandRateCounter;
};
