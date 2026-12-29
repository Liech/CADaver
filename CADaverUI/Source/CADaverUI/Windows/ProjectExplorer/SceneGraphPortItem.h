#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"

#include <imgui.h>
#include <memory>
#include <string>
#include <vector>

namespace CADacomb::SceneGraph
{
    class Port;
}

// View-model data describing a single SceneNode port for ProjectWindow.
class SceneGraphPortItem final
{
  public:
    SceneGraphPortItem();
    virtual ~SceneGraphPortItem();

    const CADacomb::GUID&                              getPort() const;
    void                                               setPort(const CADacomb::GUID& port);
    const std::string&                                 getName() const;
    void                                               setName(const std::string& name);
    const std::string&                                 getClassName() const;
    void                                               setClassName(const std::string& className);
    const std::string&                                 getType() const;
    void                                               setType(const std::string& type);
    CADacomb::SceneGraph::PortGender                   getGender() const;
    void                                               setGender(CADacomb::SceneGraph::PortGender gender);
    ImU32                                              getColor() const;
    void                                               setColor(ImU32 color);
    size_t                                             getMaxAttachments() const;
    void                                               setMaxAttachments(size_t maxAttachments);
    size_t                                             getMaxLinks() const;
    void                                               setMaxLinks(size_t maxLinks);
    const std::vector<double>&                         getDefaultParameters() const;
    void                                               setDefaultParameters(const std::vector<double>& defaultParameters);
    const std::shared_ptr<CADacomb::SceneGraph::Port>& getPortObject() const;
    void                                               setPortObject(const std::shared_ptr<CADacomb::SceneGraph::Port>& portObject);

  private:
    CADacomb::GUID                              port;
    std::string                                 name;
    std::string                                 className;
    std::string                                 type;
    CADacomb::SceneGraph::PortGender            gender         = CADacomb::SceneGraph::PortGender::Neutral;
    ImU32                                       color          = IM_COL32(128, 128, 128, 255);
    size_t                                      maxAttachments = 0;
    size_t                                      maxLinks       = 0;
    std::vector<double>                         defaultParameters;
    std::shared_ptr<CADacomb::SceneGraph::Port> portObject;
};
