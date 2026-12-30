#include "Geometry/Voxel/VoxelAssetLoader.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Volume/SVO/SVOFile.h"
#include "Core/Utility/IOValueGrabber.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Geometry/Voxel/Voxel8BitResource.h"
#include "Region/BoxRegionAsset.h"

#include <sstream>
#include <vector>

VoxelAssetLoader::VoxelAssetLoader() {}

VoxelAssetLoader::~VoxelAssetLoader() {}

std::shared_ptr<Asset> VoxelAssetLoader::load(const std::string& name, const Polyglot::Node& source) const
{
    std::vector<std::shared_ptr<Asset>> bundle = loadBundle(name, source);
    if (bundle.empty())
    {
        return nullptr;
    }
    return bundle.front();
}

std::vector<std::shared_ptr<Asset>> VoxelAssetLoader::loadBundle(const std::string& name, const Polyglot::Node& source) const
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
        return {};
    }

    if (auto* rawU8 = dynamic_cast<CADacomb::SVO<uint8_t>*>(svo.get()))
    {
        svo.release();
        auto resource = std::make_shared<Voxel8BitResource>();
        resource->setName(name);
        resource->setSVO(std::unique_ptr<CADacomb::SVO<uint8_t>>(rawU8));
        if (bounds.getSize().x <= 0.0 || bounds.getSize().y <= 0.0 || bounds.getSize().z <= 0.0)
        {
            bounds = CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(static_cast<double>(resource->getDimension())));
        }
        auto boxRegion = std::make_shared<BoxRegionAsset>();
        boxRegion->setName(name);
        boxRegion->setBounds(bounds);
        bar.addProgress(1);
        return { boxRegion, resource };
    }

    if (auto* rawBool = dynamic_cast<CADacomb::SVO<bool>*>(svo.get()))
    {
        svo.release();
        auto resource = std::make_shared<Voxel1BitResource>();
        resource->setName(name);
        resource->setSVO(std::unique_ptr<CADacomb::SVO<bool>>(rawBool));
        if (bounds.getSize().x <= 0.0 || bounds.getSize().y <= 0.0 || bounds.getSize().z <= 0.0)
        {
            bounds = CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(static_cast<double>(resource->getDimension())));
        }
        auto boxRegion = std::make_shared<BoxRegionAsset>();
        boxRegion->setName(name);
        boxRegion->setBounds(bounds);
        bar.addProgress(1);
        return { boxRegion, resource };
    }

    return {};
}
