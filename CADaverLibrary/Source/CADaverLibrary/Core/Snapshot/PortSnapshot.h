#pragma once

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "CADacomb/Core/Util/GUID.h"
#include "Polyglot/Node.h"

#include <cstddef>
#include <string>

namespace CADacomb::SceneGraph
{
    class Port;
}

// Asset-agnostic, immutable-friendly snapshot of a single SceneNode port for frontend state mirrors.
class PortSnapshot
{
  public:
    PortSnapshot();
    virtual ~PortSnapshot();

    static PortSnapshot fromPort(const CADacomb::SceneGraph::Port& port);
    static PortSnapshot fromNode(const Polyglot::Node& node);
    Polyglot::Node      toNode() const;

    const CADacomb::GUID&            getId() const;
    void                             setId(const CADacomb::GUID& newId);
    const std::string&               getName() const;
    void                             setName(const std::string& newName);
    const std::string&               getClassName() const;
    void                             setClassName(const std::string& newClassName);
    const std::string&               getType() const;
    void                             setType(const std::string& newType);
    CADacomb::SceneGraph::PortGender getGender() const;
    void                             setGender(CADacomb::SceneGraph::PortGender newGender);
    size_t                           getMaxAttachments() const;
    void                             setMaxAttachments(size_t count);
    size_t                           getMaxLinks() const;
    void                             setMaxLinks(size_t count);
    bool                             isRoadblock() const;
    void                             setRoadblock(bool newRoadblock);

    bool isCompatibleWith(const PortSnapshot& other) const;

  private:
    CADacomb::GUID                   id;
    std::string                      name;
    std::string                      className;
    std::string                      type;
    CADacomb::SceneGraph::PortGender gender         = CADacomb::SceneGraph::PortGender::Neutral;
    size_t                           maxAttachments = 0;
    size_t                           maxLinks       = 0;
    bool                             roadblock      = false;
};
