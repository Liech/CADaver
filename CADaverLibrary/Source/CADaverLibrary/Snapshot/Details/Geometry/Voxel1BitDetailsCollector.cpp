#include "Snapshot/Details/Geometry/Voxel1BitDetailsCollector.h"

#include "Database/Asset/Geometry/VoxelAsset1Bit.h"

Voxel1BitDetailsCollector::Voxel1BitDetailsCollector() {}

Voxel1BitDetailsCollector::~Voxel1BitDetailsCollector() {}

void Voxel1BitDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& voxel   = static_cast<const VoxelAsset1Bit&>(asset);
    target["dimension"] = voxel.getDimension();
}
