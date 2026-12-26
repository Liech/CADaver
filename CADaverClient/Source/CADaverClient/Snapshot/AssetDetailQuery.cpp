#include "CADaverClient/Snapshot/AssetDetailQuery.h"

#include <utility>

AssetDetailQuery::AssetDetailQuery() {}

AssetDetailQuery::AssetDetailQuery(bool successInput, Polyglot::Node dataInput)
  : success(successInput)
  , data(std::move(dataInput))
{
}

AssetDetailQuery::~AssetDetailQuery() {}

AssetDetailQuery AssetDetailQuery::succeeded(Polyglot::Node dataInput)
{
    return AssetDetailQuery(true, std::move(dataInput));
}

AssetDetailQuery AssetDetailQuery::failed()
{
    return AssetDetailQuery();
}

bool AssetDetailQuery::isSuccess() const
{
    return success;
}

const Polyglot::Node& AssetDetailQuery::getData() const
{
    return data;
}
