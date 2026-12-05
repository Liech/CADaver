#pragma once

#include "CADacomb/Util/GUID.h"

#include <string>

class GatedDatabase;
class Windows;

// Renders port-specific creation and computation context menu items when clicking a port pill.
class PortContextMenu
{
  public:
    PortContextMenu();
    virtual ~PortContextMenu();

    bool hasItems(const std::string& portType, const std::string& assetType) const;
    void render(GatedDatabase& gatedDatabase, Windows& windows, const CADacomb::GUID& nodeId, const std::string& assetType, const std::string& portType) const;
};
