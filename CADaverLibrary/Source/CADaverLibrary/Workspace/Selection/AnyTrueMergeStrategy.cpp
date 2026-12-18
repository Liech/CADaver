#include "Workspace/Selection/AnyTrueMergeStrategy.h"

AnyTrueMergeStrategy::AnyTrueMergeStrategy() {}

AnyTrueMergeStrategy::~AnyTrueMergeStrategy() {}

const AnyTrueMergeStrategy& AnyTrueMergeStrategy::instance()
{
    static const AnyTrueMergeStrategy singleton;
    return singleton;
}

bool AnyTrueMergeStrategy::merge(const std::array<bool, 8>& inputs) const
{
    for (bool value : inputs)
    {
        if (value)
        {
            return true;
        }
    }
    return false;
}
