#include "CADaverClient/Snapshot/ProjectSnapshot.h"

#include <unordered_set>
#include <utility>

ProjectSnapshot::ProjectSnapshot() {}

ProjectSnapshot::~ProjectSnapshot() {}

ProjectSnapshot ProjectSnapshot::fromNode(const Polyglot::Node& node)
{
    ProjectSnapshot snapshot;
    snapshot.rootNodeId  = CADacomb::GUID(node["rootNodeId"].asString());
    snapshot.currentTime = node["currentTime"].asDouble();

    const std::vector<Polyglot::Node>& rootPortsArray = node["rootPorts"].asArray();
    snapshot.rootPorts.reserve(rootPortsArray.size());
    for (const Polyglot::Node& portNode : rootPortsArray)
    {
        snapshot.rootPorts.push_back(PortSnapshot::fromNode(portNode));
    }

    const std::vector<Polyglot::Node>& assetsArray = node["assets"].asArray();
    snapshot.assets.reserve(assetsArray.size());
    for (const Polyglot::Node& assetNode : assetsArray)
    {
        snapshot.assets.push_back(AssetSnapshot::fromNode(assetNode));
    }

    const std::vector<Polyglot::Node>& connsArray = node["connections"].asArray();
    snapshot.connections.reserve(connsArray.size());
    for (const Polyglot::Node& connNode : connsArray)
    {
        snapshot.connections.push_back(ConnectionSnapshot::fromNode(connNode));
    }

    if (node.contains("selectionRevision"))
    {
        snapshot.selectionRevision = static_cast<size_t>(node["selectionRevision"].asInt64());
    }
    if (node.contains("preferences"))
    {
        snapshot.preferences.fromNode(node["preferences"]);
    }

    snapshot.rebuildAssetIndex();
    return snapshot;
}

Polyglot::Node ProjectSnapshot::toNode() const
{
    std::vector<Polyglot::Node> rootPortsArray;
    rootPortsArray.reserve(rootPorts.size());
    for (const PortSnapshot& port : rootPorts)
    {
        rootPortsArray.push_back(port.toNode());
    }

    std::vector<Polyglot::Node> assetsArray;
    assetsArray.reserve(assets.size());
    for (const AssetSnapshot& asset : assets)
    {
        assetsArray.push_back(asset.toNode());
    }

    std::vector<Polyglot::Node> connsArray;
    connsArray.reserve(connections.size());
    for (const ConnectionSnapshot& conn : connections)
    {
        connsArray.push_back(conn.toNode());
    }

    return Polyglot::Node({
      {        "rootNodeId",                   rootNodeId.toString() },
      {         "rootPorts",                          rootPortsArray },
      {            "assets",                             assetsArray },
      {       "connections",                              connsArray },
      {       "currentTime",                             currentTime },
      { "selectionRevision", static_cast<int64_t>(selectionRevision) },
      {       "preferences",                    preferences.toNode() }
    });
}

const CADacomb::GUID& ProjectSnapshot::getRootNodeId() const
{
    return rootNodeId;
}

void ProjectSnapshot::setRootNodeId(const CADacomb::GUID& id)
{
    rootNodeId = id;
}

const std::vector<PortSnapshot>& ProjectSnapshot::getRootPorts() const
{
    return rootPorts;
}

void ProjectSnapshot::setRootPorts(std::vector<PortSnapshot> ports)
{
    rootPorts = std::move(ports);
}

void ProjectSnapshot::addRootPort(const PortSnapshot& port)
{
    rootPorts.push_back(port);
}

const std::vector<AssetSnapshot>& ProjectSnapshot::getAssets() const
{
    return assets;
}

std::vector<AssetSnapshot> ProjectSnapshot::getAssets(const CADacomb::GUID& rootId, bool stopOnRoadblocks) const
{
    std::vector<AssetSnapshot> result;
    if (rootId != rootNodeId && !findAsset(rootId).has_value())
    {
        return result;
    }

    std::unordered_set<std::string> visited;
    visited.insert(rootId.toString());

    std::vector<CADacomb::GUID> queue;
    queue.push_back(rootId);

    for (size_t i = 0; i < queue.size(); i++)
    {
        const CADacomb::GUID currentId = queue[i];
        for (const ConnectionSnapshot& conn : connections)
        {
            if (conn.getMode() != CADacomb::SceneGraph::ConnectionMode::Attach || conn.getParentNodeId() != currentId)
            {
                continue;
            }

            if (stopOnRoadblocks && currentId != rootId)
            {
                std::optional<PortSnapshot> parentPort = findPortSnapshot(conn.getParentNodeId(), conn.getParentPortId());
                std::optional<PortSnapshot> childPort  = findPortSnapshot(conn.getChildNodeId(), conn.getChildPortId());
                if ((parentPort.has_value() && parentPort->isRoadblock()) || (childPort.has_value() && childPort->isRoadblock()))
                {
                    continue;
                }
            }

            const CADacomb::GUID& childId = conn.getChildNodeId();
            if (visited.insert(childId.toString()).second)
            {
                std::optional<AssetSnapshot> childAsset = findAsset(childId);
                if (childAsset.has_value())
                {
                    result.push_back(*childAsset);
                }
                queue.push_back(childId);
            }
        }
    }

    return result;
}

void ProjectSnapshot::setAssets(std::vector<AssetSnapshot> newAssets)
{
    assets = std::move(newAssets);
    rebuildAssetIndex();
}

void ProjectSnapshot::addAsset(const AssetSnapshot& asset)
{
    assetIndexByGuid[asset.getId().toString()] = assets.size();
    assets.push_back(asset);
}

const std::vector<ConnectionSnapshot>& ProjectSnapshot::getConnections() const
{
    return connections;
}

void ProjectSnapshot::setConnections(std::vector<ConnectionSnapshot> newConnections)
{
    connections = std::move(newConnections);
}

void ProjectSnapshot::addConnection(const ConnectionSnapshot& connection)
{
    connections.push_back(connection);
}

double ProjectSnapshot::getCurrentTime() const
{
    return currentTime;
}

void ProjectSnapshot::setCurrentTime(double time)
{
    currentTime = time;
}

size_t ProjectSnapshot::getStateRevision() const
{
    return stateRevision;
}

void ProjectSnapshot::setStateRevision(size_t revision)
{
    stateRevision = revision;
}

size_t ProjectSnapshot::getSelectionRevision() const
{
    return selectionRevision;
}

void ProjectSnapshot::setSelectionRevision(size_t revision)
{
    selectionRevision = revision;
}

const Preferences& ProjectSnapshot::getPreferences() const
{
    return preferences;
}

void ProjectSnapshot::setPreferences(const Preferences& newPreferences)
{
    preferences = newPreferences;
}

std::optional<AssetSnapshot> ProjectSnapshot::findAsset(const CADacomb::GUID& id) const
{
    std::unordered_map<std::string, size_t>::const_iterator it = assetIndexByGuid.find(id.toString());
    if (it == assetIndexByGuid.end() || it->second >= assets.size())
    {
        return std::nullopt;
    }
    return assets[it->second];
}

bool ProjectSnapshot::isAssetSelected(const CADacomb::GUID& id) const
{
    std::optional<AssetSnapshot> asset = findAsset(id);
    return asset.has_value() && asset->isSelected();
}

std::optional<AssetSnapshot> ProjectSnapshot::findLinkedAsset(const CADacomb::GUID& parentAssetId, const std::string& portType) const
{
    std::optional<AssetSnapshot> parentAsset = findAsset(parentAssetId);
    if (!parentAsset.has_value())
    {
        return std::nullopt;
    }

    for (const ConnectionSnapshot& conn : connections)
    {
        if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn.getParentNodeId() == parentAssetId)
        {
            std::optional<PortSnapshot> parentPort = parentAsset->findPort(conn.getParentPortId());
            if (parentPort.has_value() && parentPort->getType() == portType)
            {
                return findAsset(conn.getChildNodeId());
            }
        }
    }
    return std::nullopt;
}

std::vector<AssetSnapshot> ProjectSnapshot::findLinkedAssets(const CADacomb::GUID& parentAssetId, const std::string& portType) const
{
    std::vector<AssetSnapshot>   result;
    std::optional<AssetSnapshot> parentAsset = findAsset(parentAssetId);
    if (!parentAsset.has_value())
    {
        return result;
    }

    for (const ConnectionSnapshot& conn : connections)
    {
        if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn.getParentNodeId() == parentAssetId)
        {
            std::optional<PortSnapshot> parentPort = parentAsset->findPort(conn.getParentPortId());
            if (parentPort.has_value() && parentPort->getType() == portType)
            {
                std::optional<AssetSnapshot> child = findAsset(conn.getChildNodeId());
                if (child.has_value())
                {
                    result.push_back(*child);
                }
            }
        }
    }
    return result;
}

std::vector<AssetSnapshot> ProjectSnapshot::getAssetsByType(const std::string& type) const
{
    std::vector<AssetSnapshot> result;
    for (const AssetSnapshot& asset : assets)
    {
        if (asset.getType() == type)
        {
            result.push_back(asset);
        }
    }
    return result;
}

std::vector<AssetSnapshot> ProjectSnapshot::getSelectedAssets() const
{
    std::vector<AssetSnapshot> result;
    for (const AssetSnapshot& asset : assets)
    {
        if (asset.isSelected())
        {
            result.push_back(asset);
        }
    }
    return result;
}

std::vector<ConnectionSnapshot> ProjectSnapshot::getOutgoingConnections(const CADacomb::GUID& parentId, CADacomb::SceneGraph::ConnectionMode mode) const
{
    std::vector<ConnectionSnapshot> result;
    for (const ConnectionSnapshot& conn : connections)
    {
        if (conn.getParentNodeId() == parentId && conn.getMode() == mode)
        {
            result.push_back(conn);
        }
    }
    return result;
}

std::vector<ConnectionSnapshot> ProjectSnapshot::getIncomingConnections(const CADacomb::GUID& childId) const
{
    std::vector<ConnectionSnapshot> result;
    for (const ConnectionSnapshot& conn : connections)
    {
        if (conn.getChildNodeId() == childId)
        {
            result.push_back(conn);
        }
    }
    return result;
}

std::optional<ConnectionSnapshot> ProjectSnapshot::findParentAttachment(const CADacomb::GUID& childId) const
{
    for (const ConnectionSnapshot& conn : connections)
    {
        if (conn.getChildNodeId() == childId && conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Attach)
        {
            return conn;
        }
    }
    return std::nullopt;
}

void ProjectSnapshot::setAssetDetailProvider(const CADacomb::GUID& id, std::function<AssetDetailQuery()> provider)
{
    std::unordered_map<std::string, size_t>::const_iterator it = assetIndexByGuid.find(id.toString());
    if (it != assetIndexByGuid.end() && it->second < assets.size())
    {
        assets[it->second].setDetailProvider(std::move(provider));
    }
}

void ProjectSnapshot::setAssetBulkViewProvider(const CADacomb::GUID& id, std::function<std::unique_ptr<BulkViewRAII>()> provider)
{
    std::unordered_map<std::string, size_t>::const_iterator it = assetIndexByGuid.find(id.toString());
    if (it != assetIndexByGuid.end() && it->second < assets.size())
    {
        assets[it->second].setBulkViewProvider(std::move(provider));
    }
}

void ProjectSnapshot::setAssetSelectionViewProvider(const CADacomb::GUID& id, std::function<std::unique_ptr<SelectionViewRAII>()> provider)
{
    std::unordered_map<std::string, size_t>::const_iterator it = assetIndexByGuid.find(id.toString());
    if (it != assetIndexByGuid.end() && it->second < assets.size())
    {
        assets[it->second].setSelectionViewProvider(std::move(provider));
    }
}

size_t ProjectSnapshot::countPortConnections(const CADacomb::GUID& portId) const
{
    size_t count = 0;
    for (const ConnectionSnapshot& conn : connections)
    {
        if (conn.getParentPortId() == portId || conn.getChildPortId() == portId)
        {
            count++;
        }
    }
    return count;
}

std::optional<PortSnapshot> ProjectSnapshot::findPortSnapshot(const CADacomb::GUID& ownerId, const CADacomb::GUID& portId) const
{
    if (ownerId == rootNodeId)
    {
        for (const PortSnapshot& port : rootPorts)
        {
            if (port.getId() == portId)
            {
                return port;
            }
        }
        return std::nullopt;
    }

    std::optional<AssetSnapshot> asset = findAsset(ownerId);
    if (!asset.has_value())
    {
        return std::nullopt;
    }
    return asset->findPort(portId);
}

void ProjectSnapshot::rebuildAssetIndex()
{
    assetIndexByGuid.clear();
    assetIndexByGuid.reserve(assets.size());
    for (size_t i = 0; i < assets.size(); i++)
    {
        assetIndexByGuid[assets[i].getId().toString()] = i;
    }
}
