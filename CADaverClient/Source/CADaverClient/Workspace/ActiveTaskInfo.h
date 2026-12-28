#pragma once

#include "CADacomb/Core/Util/GUID.h"

#include <string>
#include <vector>

// Metadata describing an active asynchronous background task tracked locally by Workspace.
struct ActiveTaskInfo
{
    CADacomb::GUID              taskGuid;
    std::string                 operationName;
    std::string                 displayName;
    std::vector<CADacomb::GUID> assetGuids;
};
