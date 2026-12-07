#pragma once

#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

class SceneGraphPortItem;

// Factory returning specialized PortTag widgets by port class name or port type, falling back to PortTag.
class PortTagFactory
{
  public:
    PortTagFactory();
    virtual ~PortTagFactory();

    void           registerTagByClass(const std::string& portClassName, std::function<std::unique_ptr<PortTag>()> creator);
    void           registerTagByType(const std::string& portType, std::function<std::unique_ptr<PortTag>()> creator);
    const PortTag& getTag(const SceneGraphPortItem& port) const;

  private:
    std::unordered_map<std::string, std::unique_ptr<PortTag>> classTags;
    std::unordered_map<std::string, std::unique_ptr<PortTag>> typeTags;
    PortTag                                                   defaultTag;
};
