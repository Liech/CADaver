#include "UI/ContextMenu/SubObject/SubObjectContextMenuFactory.h"

#include "UI/ContextMenu/SubObject/CadFaceSubObjectContextMenu.h"
#include "UI/ContextMenu/SubObject/SubObjectContextMenu.h"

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
