#include "Snapshot/Details/Geometry/Voxel8BitDetailsCollector.h"

#include "Database/Asset/Geometry/VoxelAsset8Bit.h"

Voxel8BitDetailsCollector::Voxel8BitDetailsCollector() {}

Voxel8BitDetailsCollector::~Voxel8BitDetailsCollector() {}

void Voxel8BitDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& voxel   = static_cast<const VoxelAsset8Bit&>(asset);
    target["dimension"] = voxel.getDimension();
}
