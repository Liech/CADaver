#pragma once

#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <string>

// Configurable Link-mode PortTag holding icon and description metadata.
class LinkPortTag : public PortTag
{
  public:
    LinkPortTag(const std::string& iconName, const std::string& description);
    virtual ~LinkPortTag();

    std::string getIconName() const override;
    std::string getDescription(const SceneGraphPortItem& port) const override;

  private:
    std::string iconName;
    std::string description;
};
