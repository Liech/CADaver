#include "Snapshot/Details/Resource/TextureResourceDetailsCollector.h"

#include "Database/Asset/Resource/TextureResource.h"
#include "Snapshot/Details/TexturePreviewHelper.h"

TextureResourceDetailsCollector::TextureResourceDetailsCollector() {}

TextureResourceDetailsCollector::~TextureResourceDetailsCollector() {}

void TextureResourceDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& texResource = static_cast<const TextureResource&>(asset);
    TexturePreviewHelper::populate(&texResource, target);
}
