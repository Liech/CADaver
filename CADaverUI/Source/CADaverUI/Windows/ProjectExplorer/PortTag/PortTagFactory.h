#pragma once


#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

class GatedDatabase;
class PortTag;
class ProjectSnapshot;

namespace CADacomb::SceneGraph
{
    class Port;
}

// Factory creating specialized PortTag instances by port class name or port type, falling back to DefaultPortTag.
class PortTagFactory
{
  public:
    PortTagFactory();
    virtual ~PortTagFactory();

    static PortTagFactory& getInstance();

    void registerTagByClass(const std::string&                                                                                                                  portClassName,
                            std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&, const ProjectSnapshot&)> creator);
    void registerTagByType(const std::string& portType, std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&, const ProjectSnapshot&)> creator);

    std::unique_ptr<PortTag> getTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot) const;

  private:
    std::unordered_map<std::string, std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&, const ProjectSnapshot&)>> classCreators;
    std::unordered_map<std::string, std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&, const ProjectSnapshot&)>> typeCreators;
};
