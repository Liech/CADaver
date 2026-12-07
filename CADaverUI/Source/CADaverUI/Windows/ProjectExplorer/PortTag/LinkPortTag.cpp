#include "Windows/ProjectExplorer/PortTag/LinkPortTag.h"

LinkPortTag::LinkPortTag(const std::string& iconName, const std::string& description)
  : iconName(iconName)
  , description(description)
{
}

LinkPortTag::~LinkPortTag() {}

std::string LinkPortTag::getIconName() const
{
    return iconName;
}

std::string LinkPortTag::getDescription(const SceneGraphPortItem& port) const
{
    (void)port;
    return description;
}
