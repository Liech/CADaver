#pragma once

#include "CADaverClient/Execution/SequencedCommand.h"

#include <cstdint>
#include <functional>

namespace CADacomb
{
    class GUID;
}

// Orders, seeds, and stamps mutating commands before execution on GatedDatabase.
class CommandSequencer
{
  public:
    virtual ~CommandSequencer();

    virtual const CADacomb::GUID& getLocalClientId() const                                                  = 0;
    virtual uint64_t              getLastSequenceNumber() const                                             = 0;
    virtual SequencedCommand      submit(const Polyglot::Node& command)                                     = 0;
    virtual Polyglot::Node        submitAndExecute(const Polyglot::Node& command)                           = 0;
    virtual void                  wait()                                                                    = 0;
    virtual void                  setCommandObserver(std::function<void(const SequencedCommand&)> observer) = 0;
};
