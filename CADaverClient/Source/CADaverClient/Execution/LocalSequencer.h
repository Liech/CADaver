#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Core/Util/Random.h"
#include "CADaverClient/Execution/CommandSequencer.h"

#include <cstdint>
#include <functional>

class GatedDatabase;

// Single-process CommandSequencer assigning monotonic sequence numbers and deterministic seeds locally.
class LocalSequencer : public CommandSequencer
{
  public:
    explicit LocalSequencer(GatedDatabase& gatedDatabase);
    LocalSequencer(GatedDatabase& gatedDatabase, const CADacomb::GUID& clientId, uint64_t initialSeed);
    virtual ~LocalSequencer();

    virtual const CADacomb::GUID& getLocalClientId() const override;
    virtual uint64_t              getLastSequenceNumber() const override;
    virtual SequencedCommand      submit(const Polyglot::Node& command) override;
    virtual Polyglot::Node        submitAndExecute(const Polyglot::Node& command) override;
    virtual void                  wait() override;
    virtual void                  setCommandObserver(std::function<void(const SequencedCommand&)> observer) override;

    void           setWaitCallback(std::function<void()> callback);
    Polyglot::Node executeSequenced(const SequencedCommand& sequenced);

  private:
    GatedDatabase&                               gatedDatabase;
    CADacomb::GUID                               localClientId;
    CADacomb::Random                             seedGenerator;
    uint64_t                                     nextSequenceNumber = 1;
    std::function<void(const SequencedCommand&)> commandObserver;
    std::function<void()>                        waitCallback;
};
