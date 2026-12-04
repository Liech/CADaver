#include "IO/AssetLoader/AssetLoader.h"

AssetLoader::AssetLoader() {}

AssetLoader::~AssetLoader() {}

std::vector<std::shared_ptr<Asset>> AssetLoader::loadBundle(const std::string& name, const Polyglot::Node& source) const
{
    std::shared_ptr<Asset> asset = load(name, source);
    if (!asset)
    {
        return {};
    }
    return { asset };
}
