#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Polyglot/Node.h"
#include "CADaverClient/Snapshot/AssetSnapshot.h"
#include "CADaverClient/Snapshot/ConnectionSnapshot.h"
#include "CADaverClient/Snapshot/PortSnapshot.h"
#include "Workspace/Preferences/Preferences.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

// Asset-agnostic, self-contained frontend snapshot of the project state (assets, scene graph connections, root ports, selection, and timeline).
class ProjectSnapshot
{
  public:
    ProjectSnapshot();
    virtual ~ProjectSnapshot();

    static ProjectSnapshot fromNode(const Polyglot::Node& node);
    Polyglot::Node         toNode() const;

    const CADacomb::GUID&                  getRootNodeId() const;
    void                                   setRootNodeId(const CADacomb::GUID& id);
    const std::vector<PortSnapshot>&       getRootPorts() const;
    void                                   setRootPorts(std::vector<PortSnapshot> ports);
    void                                   addRootPort(const PortSnapshot& port);
    const std::vector<AssetSnapshot>&      getAssets() const;
    std::vector<AssetSnapshot>             getAssets(const CADacomb::GUID& rootId, bool stopOnRoadblocks) const;
    void                                   setAssets(std::vector<AssetSnapshot> newAssets);
    void                                   addAsset(const AssetSnapshot& asset);
    const std::vector<ConnectionSnapshot>& getConnections() const;
    void                                   setConnections(std::vector<ConnectionSnapshot> newConnections);
    void                                   addConnection(const ConnectionSnapshot& connection);
    double                                 getCurrentTime() const;
    void                                   setCurrentTime(double time);
    size_t                                 getStateRevision() const;
    void                                   setStateRevision(size_t revision);
    size_t                                 getSelectionRevision() const;
    void                                   setSelectionRevision(size_t revision);
    const Preferences&                     getPreferences() const;
    void                                   setPreferences(const Preferences& newPreferences);

    std::optional<AssetSnapshot>      findAsset(const CADacomb::GUID& id) const;
    bool                              isAssetSelected(const CADacomb::GUID& id) const;
    std::optional<AssetSnapshot>      findLinkedAsset(const CADacomb::GUID& parentAssetId, const std::string& portType) const;
    std::vector<AssetSnapshot>        findLinkedAssets(const CADacomb::GUID& parentAssetId, const std::string& portType) const;
    std::vector<AssetSnapshot>        getAssetsByType(const std::string& type) const;
    std::vector<AssetSnapshot>        getSelectedAssets() const;
    std::vector<ConnectionSnapshot>   getOutgoingConnections(const CADacomb::GUID& parentId, CADacomb::SceneGraph::ConnectionMode mode) const;
    std::vector<ConnectionSnapshot>   getIncomingConnections(const CADacomb::GUID& childId) const;
    std::optional<ConnectionSnapshot> findParentAttachment(const CADacomb::GUID& childId) const;
    void                              setAssetDetailProvider(const CADacomb::GUID& id, std::function<AssetDetailQuery()> provider);
    void                              setAssetBulkViewProvider(const CADacomb::GUID& id, std::function<std::unique_ptr<BulkViewRAII>()> provider);
    void                              setAssetSelectionViewProvider(const CADacomb::GUID& id, std::function<std::unique_ptr<SelectionViewRAII>()> provider);
    size_t                            countPortConnections(const CADacomb::GUID& portId) const;

  private:
    std::optional<PortSnapshot> findPortSnapshot(const CADacomb::GUID& ownerId, const CADacomb::GUID& portId) const;
    void                        rebuildAssetIndex();

    CADacomb::GUID                          rootNodeId;
    std::vector<PortSnapshot>               rootPorts;
    std::vector<AssetSnapshot>              assets;
    std::vector<ConnectionSnapshot>         connections;
    double                                  currentTime       = 0.0;
    size_t                                  stateRevision     = 0;
    size_t                                  selectionRevision = 0;
    Preferences                             preferences;
    std::unordered_map<std::string, size_t> assetIndexByGuid;
};
