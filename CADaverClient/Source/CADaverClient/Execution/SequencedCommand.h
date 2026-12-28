#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Polyglot/Node.h"

#include <cstdint>

// Sequenced command envelope carrying ordering, deterministic seed, and originating client metadata.
struct SequencedCommand
{
    uint64_t       sequenceNumber = 0;
    uint64_t       commandSeed    = 0;
    CADacomb::GUID originClientId;
    Polyglot::Node command;
};
