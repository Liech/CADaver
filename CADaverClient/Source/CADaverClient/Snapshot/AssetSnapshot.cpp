#include "CADaverClient/Snapshot/AssetSnapshot.h"

#include "Core/BulkView/BulkViewRAII.h"
#include "Core/BulkView/SelectionViewRAII.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include <utility>

AssetSnapshot::AssetSnapshot() {}

AssetSnapshot::~AssetSnapshot() {}

AssetSnapshot AssetSnapshot::fromNode(const Polyglot::Node& node)
{
    AssetSnapshot snapshot;
    snapshot.id          = CADacomb::GUID(node["id"].asString());
    snapshot.name        = node["name"].asString();
    snapshot.type        = node["type"].asString();
    snapshot.description = node.contains("description") ? node["description"].asString() : std::string();
    snapshot.revision    = node["revision"].asSize();
    snapshot.sizeInBytes = node["sizeInBytes"].asSize();
    snapshot.visible     = node["visible"].asBool();
    snapshot.selected    = node["selected"].asBool();

    const std::vector<Polyglot::Node>& portsArray = node["ports"].asArray();
    snapshot.ports.reserve(portsArray.size());
    for (const Polyglot::Node& portNode : portsArray)
    {
        snapshot.ports.push_back(PortSnapshot::fromNode(portNode));
    }
    return snapshot;
}

Polyglot::Node AssetSnapshot::toNode() const
{
    std::vector<Polyglot::Node> portsArray;
    portsArray.reserve(ports.size());
    for (const PortSnapshot& port : ports)
    {
        portsArray.push_back(port.toNode());
    }

    return Polyglot::Node({
      {          "id", id.toString() },
      {        "name",          name },
      {        "type",          type },
      { "description",   description },
      {    "revision",      revision },
      { "sizeInBytes",   sizeInBytes },
      {     "visible",       visible },
      {    "selected",      selected },
      {       "ports",    portsArray }
    });
}

const CADacomb::GUID& AssetSnapshot::getId() const
{
    return id;
}

void AssetSnapshot::setId(const CADacomb::GUID& newId)
{
    id = newId;
}

const std::string& AssetSnapshot::getName() const
{
    return name;
}

void AssetSnapshot::setName(const std::string& newName)
{
    name = newName;
}

const std::string& AssetSnapshot::getType() const
{
    return type;
}

void AssetSnapshot::setType(const std::string& newType)
{
    type = newType;
}

const std::string& AssetSnapshot::getDescription() const
{
    return description;
}

void AssetSnapshot::setDescription(const std::string& newDescription)
{
    description = newDescription;
}

size_t AssetSnapshot::getRevision() const
{
    return revision;
}

void AssetSnapshot::setRevision(size_t newRevision)
{
    revision = newRevision;
}

size_t AssetSnapshot::getSizeInBytes() const
{
    return sizeInBytes;
}

void AssetSnapshot::setSizeInBytes(size_t bytes)
{
    sizeInBytes = bytes;
}

bool AssetSnapshot::isVisible() const
{
    return visible;
}

void AssetSnapshot::setVisible(bool value)
{
    visible = value;
}

bool AssetSnapshot::isSelected() const
{
    return selected;
}

void AssetSnapshot::setSelected(bool value)
{
    selected = value;
}

const std::vector<PortSnapshot>& AssetSnapshot::getPorts() const
{
    return ports;
}

void AssetSnapshot::setPorts(std::vector<PortSnapshot> newPorts)
{
    ports = std::move(newPorts);
}

void AssetSnapshot::addPort(const PortSnapshot& port)
{
    ports.push_back(port);
}

std::optional<PortSnapshot> AssetSnapshot::findPort(const CADacomb::GUID& portId) const
{
    for (const PortSnapshot& port : ports)
    {
        if (port.getId() == portId)
        {
            return port;
        }
    }
    return std::nullopt;
}

AssetDetailQuery AssetSnapshot::getDetails() const
{
    if (!detailProvider)
    {
        return AssetDetailQuery::failed();
    }
    return detailProvider();
}

void AssetSnapshot::setDetailProvider(std::function<AssetDetailQuery()> provider)
{
    detailProvider = std::move(provider);
}

std::unique_ptr<BulkViewRAII> AssetSnapshot::getBulkView() const
{
    if (!bulkViewProvider)
    {
        return nullptr;
    }
    return bulkViewProvider();
}

void AssetSnapshot::setBulkViewProvider(std::function<std::unique_ptr<BulkViewRAII>()> provider)
{
    bulkViewProvider = std::move(provider);
}

std::unique_ptr<SelectionViewRAII> AssetSnapshot::getSelectionView() const
{
    if (!selectionViewProvider)
    {
        return nullptr;
    }
    return selectionViewProvider();
}

void AssetSnapshot::setSelectionViewProvider(std::function<std::unique_ptr<SelectionViewRAII>()> provider)
{
    selectionViewProvider = std::move(provider);
}
