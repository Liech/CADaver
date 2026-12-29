#include "Resources/Texture/TextureResourceDetailsCollector.h"

#include "Resources/Texture/IO/TexturePreviewHelper.h"
#include "Resources/Texture/TextureResource.h"

TextureResourceDetailsCollector::TextureResourceDetailsCollector() {}

TextureResourceDetailsCollector::~TextureResourceDetailsCollector() {}

void TextureResourceDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& texResource = static_cast<const TextureResource&>(asset);
    TexturePreviewHelper::populate(&texResource, target);
}
