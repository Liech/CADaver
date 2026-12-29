#pragma once

#include <memory>
#include <string>

class SubObjectContextMenu;

// Factory creating type-specific SubObjectContextMenu instances by sub-object selection type.
class SubObjectContextMenuFactory final
{
  public:
    SubObjectContextMenuFactory();
    virtual ~SubObjectContextMenuFactory();

    std::unique_ptr<SubObjectContextMenu> create(const std::string& subObjectType) const;
};
