#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Polyglot/Node.h"

#include <string>

class Project;

// Exports any supported asset from a Project directly to a file path or callback destination.
class AssetExporter final
{
  public:
    AssetExporter();
    virtual ~AssetExporter();

    static bool save(const Project& project, double currentTime, const CADacomb::GUID& assetGuid, const CADacomb::GUID& contextRegionId, const Polyglot::Node& destination, std::string& outError);
};
