#include "Geometry/Voxel/VoxelAssetLoader.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Volume/SVO/SVOFile.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "Geometry/Voxel/VoxelAsset8Bit.h"
#include "Core/Utility/IOValueGrabber.h"

#include <sstream>
#include <vector>

VoxelAssetLoader::VoxelAssetLoader() {}

VoxelAssetLoader::~VoxelAssetLoader() {}

std::shared_ptr<Asset> VoxelAssetLoader::load(const std::string& name, const Polyglot::Node& source) const
{
    CADacomb::ProgressBar bar(3, "Loading SVO asset");

    CADacomb::AABB3                   bounds;
    std::unique_ptr<CADacomb::AnySVO> svo;

    std::vector<uint8_t> bytes = IOValueGrabber::grabBytes(source);
    bar.addProgress(1);

    if (!bytes.empty())
    {
        std::string        str(bytes.begin(), bytes.end());
        std::istringstream stream(str, std::ios::binary);
        svo = CADacomb::SVOFile::load(stream, bounds);
    }
    bar.addProgress(1);

    if (!svo || bar.isCanceled())
    {
        return nullptr;
    }

    if (auto* rawU8 = dynamic_cast<CADacomb::SVO<uint8_t>*>(svo.get()))
    {
        svo.release();
        auto asset = std::make_shared<VoxelAsset8Bit>();
        asset->setName(name);
        asset->setSVO(std::unique_ptr<CADacomb::SVO<uint8_t>>(rawU8));
        if (bounds.getSize().x <= 0.0 || bounds.getSize().y <= 0.0 || bounds.getSize().z <= 0.0)
        {
            bounds = CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(static_cast<double>(asset->getDimension())));
        }
        asset->setAABB(bounds);
        bar.addProgress(1);
        return asset;
    }

    if (auto* rawBool = dynamic_cast<CADacomb::SVO<bool>*>(svo.get()))
    {
        svo.release();
        auto asset = std::make_shared<VoxelAsset1Bit>();
        asset->setName(name);
        asset->setSVO(std::unique_ptr<CADacomb::SVO<bool>>(rawBool));
        if (bounds.getSize().x <= 0.0 || bounds.getSize().y <= 0.0 || bounds.getSize().z <= 0.0)
        {
            bounds = CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(static_cast<double>(asset->getDimension())));
        }
        asset->setAABB(bounds);
        bar.addProgress(1);
        return asset;
    }

    return nullptr;
}
