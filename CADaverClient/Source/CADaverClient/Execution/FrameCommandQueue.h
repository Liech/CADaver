#pragma once

#include "Polyglot/Node.h"

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <future>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

class CommandSequencer;
class GatedDatabase;

// Thread-safe per-frame command queue that merges consecutive commands with matching mergeGuid before execution at frame start.
class FrameCommandQueue final
{
  public:
    FrameCommandQueue();
    virtual ~FrameCommandQueue();

    void              enqueue(const Polyglot::Node& command);
    std::future<void> enqueueTracked(const Polyglot::Node& command);
    size_t            process(GatedDatabase& gatedDatabase);
    size_t            process(CommandSequencer& sequencer);
    void              waitUntilFlushed();
    void              abortWaiters();
    void              clear();

    bool   isEmpty() const;
    size_t getPendingCount() const;

  private:
    static bool canMerge(const Polyglot::Node& existing, const Polyglot::Node& incoming);

    std::vector<std::pair<Polyglot::Node, std::shared_ptr<std::promise<void>>>> pendingCommands;
    mutable std::mutex                                                          mutex;
    std::condition_variable                                                     flushCv;
    uint64_t                                                                    nextEnqueueGeneration = 0;
    uint64_t                                                                    flushedGeneration     = 0;
    bool                                                                        aborted               = false;
};
