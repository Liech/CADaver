#include "CADaverClient/Snapshot/PortSnapshot.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

#include <algorithm>
#include <cstdint>
#include <limits>

namespace
{
    size_t clampToNodeRange(size_t value)
    {
        return std::min<size_t>(value, static_cast<size_t>(std::numeric_limits<int64_t>::max()));
    }
}

PortSnapshot::PortSnapshot() {}

PortSnapshot::~PortSnapshot() {}

PortSnapshot PortSnapshot::fromPort(const CADacomb::SceneGraph::Port& port)
{
    PortSnapshot snapshot;
    snapshot.id             = port.getId();
    snapshot.name           = port.getName();
    snapshot.className      = port.getClassName();
    snapshot.type           = port.getType();
    snapshot.gender         = port.getGender();
    snapshot.maxAttachments = clampToNodeRange(port.getMaxAttachments());
    snapshot.maxLinks       = clampToNodeRange(port.getMaxLinks());
    snapshot.roadblock      = port.isRoadblock();
    return snapshot;
}

PortSnapshot PortSnapshot::fromNode(const Polyglot::Node& node)
{
    PortSnapshot snapshot;
    snapshot.id             = CADacomb::GUID(node["id"].asString());
    snapshot.name           = node["name"].asString();
    snapshot.className      = node["className"].asString();
    snapshot.type           = node["type"].asString();
    snapshot.gender         = CADacomb::SceneGraph::portGenderFromString(node["gender"].asString());
    snapshot.maxAttachments = node["maxAttachments"].asSize();
    snapshot.maxLinks       = node["maxLinks"].asSize();
    snapshot.roadblock      = node.contains("isRoadblock") && node["isRoadblock"].asBool();
    return snapshot;
}

Polyglot::Node PortSnapshot::toNode() const
{
    return Polyglot::Node({
      {             "id",                          id.toString() },
      {           "name",                                   name },
      {      "className",                              className },
      {           "type",                                   type },
      {         "gender", CADacomb::SceneGraph::toString(gender) },
      { "maxAttachments",       clampToNodeRange(maxAttachments) },
      {       "maxLinks",             clampToNodeRange(maxLinks) },
      {    "isRoadblock",                              roadblock }
    });
}

const CADacomb::GUID& PortSnapshot::getId() const
{
    return id;
}

void PortSnapshot::setId(const CADacomb::GUID& newId)
{
    id = newId;
}

const std::string& PortSnapshot::getName() const
{
    return name;
}

void PortSnapshot::setName(const std::string& newName)
{
    name = newName;
}

const std::string& PortSnapshot::getClassName() const
{
    return className;
}

void PortSnapshot::setClassName(const std::string& newClassName)
{
    className = newClassName;
}

const std::string& PortSnapshot::getType() const
{
    return type;
}

void PortSnapshot::setType(const std::string& newType)
{
    type = newType;
}

CADacomb::SceneGraph::PortGender PortSnapshot::getGender() const
{
    return gender;
}

void PortSnapshot::setGender(CADacomb::SceneGraph::PortGender newGender)
{
    gender = newGender;
}

size_t PortSnapshot::getMaxAttachments() const
{
    return maxAttachments;
}

void PortSnapshot::setMaxAttachments(size_t count)
{
    maxAttachments = clampToNodeRange(count);
}

size_t PortSnapshot::getMaxLinks() const
{
    return maxLinks;
}

void PortSnapshot::setMaxLinks(size_t count)
{
    maxLinks = clampToNodeRange(count);
}

bool PortSnapshot::isRoadblock() const
{
    return roadblock;
}

void PortSnapshot::setRoadblock(bool newRoadblock)
{
    roadblock = newRoadblock;
}

bool PortSnapshot::isCompatibleWith(const PortSnapshot& other) const
{
    if (type != other.type)
    {
        return false;
    }
    if (gender == CADacomb::SceneGraph::PortGender::Neutral || other.gender == CADacomb::SceneGraph::PortGender::Neutral)
    {
        return true;
    }
    return gender != other.gender;
}
