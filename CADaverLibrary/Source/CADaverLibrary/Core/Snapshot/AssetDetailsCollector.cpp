#include "Core/Snapshot/AssetDetailsCollector.h"

#include "Core/Database/Database.h"

AssetDetailsCollector::AssetDetailsCollector() {}

AssetDetailsCollector::~AssetDetailsCollector() {}

void AssetDetailsCollector::populate(const Asset& asset, const Database& database, Polyglot::Node& target) const
{
    populate(asset, database.getProject(), target);
}
