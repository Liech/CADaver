#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

class GatedDatabase;
class PortTag;
class ProjectReadView;

namespace CADacomb::SceneGraph
{
    class Port;
}

// Factory creating specialized PortTag instances by port class name or port type, falling back to DefaultPortTag.
class PortTagFactory final
{
  public:
    PortTagFactory();
    virtual ~PortTagFactory();

    static PortTagFactory& getInstance();

    void registerTagByClass(const std::string&                                                                                                                  portClassName,
                            std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&, const ProjectReadView&)> creator);
    void registerTagByType(const std::string& portType, std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&, const ProjectReadView&)> creator);

    std::unique_ptr<PortTag> getTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView) const;

  private:
    std::unordered_map<std::string, std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&, const ProjectReadView&)>> classCreators;
    std::unordered_map<std::string, std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&, const ProjectReadView&)>> typeCreators;
};
