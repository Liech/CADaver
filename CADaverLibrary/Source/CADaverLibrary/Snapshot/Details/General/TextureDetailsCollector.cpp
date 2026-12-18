#include "Snapshot/Details/General/TextureDetailsCollector.h"

#include "Database/Asset/Resource/TextureResource.h"
#include "Database/Asset/TextureAsset.h"
#include "Database/Project.h"
#include "Snapshot/Details/TexturePreviewHelper.h"

TextureDetailsCollector::TextureDetailsCollector() {}

TextureDetailsCollector::~TextureDetailsCollector() {}

void TextureDetailsCollector::populate(const Asset& asset, const Project& project, Polyglot::Node& target) const
{
    const auto& texAsset  = static_cast<const TextureAsset&>(asset);
    target["worldWidth"]  = texAsset.getWorldSize().x;
    target["worldHeight"] = texAsset.getWorldSize().y;

    auto linkedTexture = project.getLinkedTexture(asset.getId());
    if (linkedTexture)
    {
        target["linkedTextureGuid"]     = linkedTexture->getId().toString();
        target["linkedTextureRevision"] = linkedTexture->getRevision();
    }
    else
    {
        target["linkedTextureGuid"]     = "";
        target["linkedTextureRevision"] = static_cast<size_t>(0);
    }

    TexturePreviewHelper::populate(linkedTexture.get(), target);
}
