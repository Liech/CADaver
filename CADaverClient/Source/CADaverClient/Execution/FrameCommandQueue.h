#pragma once

#include "Polyglot/Node.h"

#include <cstddef>
#include <mutex>
#include <vector>

class CommandSequencer;
class GatedDatabase;

// Thread-safe per-frame command queue that merges consecutive commands with matching mergeGuid before execution at frame start.
class FrameCommandQueue
{
  public:
    FrameCommandQueue();
    virtual ~FrameCommandQueue();

    void   enqueue(const Polyglot::Node& command);
    size_t process(GatedDatabase& gatedDatabase);
    size_t process(CommandSequencer& sequencer);
    void   clear();

    bool   isEmpty() const;
    size_t getPendingCount() const;

  private:
    static bool canMerge(const Polyglot::Node& existing, const Polyglot::Node& incoming);

    std::vector<Polyglot::Node> pendingCommands;
    mutable std::mutex          mutex;
};
