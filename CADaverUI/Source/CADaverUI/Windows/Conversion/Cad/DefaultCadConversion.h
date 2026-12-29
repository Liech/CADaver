#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Polyglot/Node.h"

#include <future>
#include <memory>

class CommandSequencer;
class Defer;
class GatedDatabase;

// Chains a default ClusterByNormal and ConvertClusteringToCad run on one triangulation asset. Must be owned by a shared_ptr; keeps itself alive until finished.
class DefaultCadConversion final : public std::enable_shared_from_this<DefaultCadConversion>
{
  public:
    DefaultCadConversion(GatedDatabase& gatedDatabase, CommandSequencer& sequencer, Defer& defer, const CADacomb::GUID& assetGuid);
    virtual ~DefaultCadConversion();

    static void start(GatedDatabase& gatedDatabase, CommandSequencer& sequencer, Defer& defer, const CADacomb::GUID& assetGuid);

  private:
    void launch();
    void schedulePoll();
    void poll();

    GatedDatabase*    gatedDatabase;
    CommandSequencer* sequencer;
    Defer*            defer;
    CADacomb::GUID    assetGuid;
    CADacomb::GUID    componentGuid;
    std::future<void> clusterFuture;
};
