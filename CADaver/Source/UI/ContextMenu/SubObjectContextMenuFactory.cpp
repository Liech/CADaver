#include "UI/ContextMenu/SubObjectContextMenuFactory.h"

#include "UI/ContextMenu/CadFaceSubObjectContextMenu.h"
#include "UI/ContextMenu/SubObjectContextMenu.h"

SubObjectContextMenuFactory::SubObjectContextMenuFactory() {}

SubObjectContextMenuFactory::~SubObjectContextMenuFactory() {}

std::unique_ptr<SubObjectContextMenu> SubObjectContextMenuFactory::create(const std::string& subObjectType) const
{
    if (subObjectType == "CadFace")
    {
        return std::make_unique<CadFaceSubObjectContextMenu>();
    }

    return nullptr;
}
