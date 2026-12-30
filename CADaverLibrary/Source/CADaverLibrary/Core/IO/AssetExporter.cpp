#include "Core/IO/AssetExporter.h"

#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/IO/AssetSaver.h"
#include "Core/IO/AssetSaverFactory.h"
#include "Core/Utility/IOValueGrabber.h"
#include "Geometry/Sdf/CurveSdfResource.h"
#include "Geometry/Sdf/SdfAssetSaver.h"
#include "Geometry/Sdf/SdfResource.h"
#include "Geometry/Voxel/VoxAssetSaver.h"
#include "Geometry/Voxel/VoxelAssetSaver.h"
#include "Region/BoxRegionAsset.h"
#include "Region/RegionContentResolver.h"
#include "Resources/ColorTable/ColorTableResource.h"
#include "Resources/Texture/TextureResource.h"

#include <algorithm>
#include <cctype>
#include <filesystem>

AssetExporter::AssetExporter() {}

AssetExporter::~AssetExporter() {}

bool AssetExporter::save(const Project& project, double currentTime, const CADacomb::GUID& assetGuid, const CADacomb::GUID& contextRegionId, const Polyglot::Node& destination, std::string& outError)
{
    std::shared_ptr<const Asset> baseAsset = project.getAsset(assetGuid);
    if (!baseAsset)
    {
        outError = "Asset not found: " + assetGuid.toString();
        return false;
    }

    std::shared_ptr<const Asset> assetToSave = baseAsset;

    if (assetToSave->getType() == "Sdf" || assetToSave->getType() == "CurveSdf")
    {
        CADacomb::GUID hostRegionId = contextRegionId;
        if (hostRegionId.isEmpty())
        {
            std::vector<CADacomb::GUID> hostIds = RegionContentResolver::getHostRegionIds(project, assetGuid);
            for (const CADacomb::GUID& hostId : hostIds)
            {
                if (std::dynamic_pointer_cast<const BoxRegionAsset>(project.getAsset(hostId)))
                {
                    hostRegionId = hostId;
                    break;
                }
            }
        }

        SdfResource   resolvedAsset;
        CADacomb::Sdf resolvedSdf;
        resolvedAsset.setName(assetToSave->getName());
        if (std::shared_ptr<const SdfResource> sdfResource = std::dynamic_pointer_cast<const SdfResource>(assetToSave))
        {
            resolvedSdf = sdfResource->resolveSdf(project, currentTime, hostRegionId);
        }
        else if (std::shared_ptr<const CurveSdfResource> curveSdfResource = std::dynamic_pointer_cast<const CurveSdfResource>(assetToSave))
        {
            resolvedSdf = curveSdfResource->resolveSdf(project, currentTime, hostRegionId);
        }
        resolvedAsset.setSdf(resolvedSdf);
        SdfAssetSaver sdfSaver(resolvedSdf.getAABB());
        if (!sdfSaver.save(resolvedAsset, destination))
        {
            outError = "Failed to save SDF asset: " + baseAsset->getName();
            return false;
        }
        return true;
    }

    if (assetToSave->getType() == "Voxel8Bit" && IOValueGrabber::isFilePath(destination))
    {
        std::string ext = std::filesystem::path(IOValueGrabber::grabFilePath(destination)).extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (ext == ".vox")
        {
            std::shared_ptr<const ColorTableResource> linkedTable = std::dynamic_pointer_cast<const ColorTableResource>(project.getLinkedAsset(assetGuid, "ColorTable"));
            CADacomb::Interpolation::ColorTable       palette     = linkedTable ? linkedTable->getColorTable() : CADacomb::Interpolation::ColorTable();
            VoxAssetSaver                             voxSaver(palette);
            if (!voxSaver.save(*assetToSave, destination))
            {
                outError = "Failed to save VOX asset: " + baseAsset->getName();
                return false;
            }
            return true;
        }
    }

    if (assetToSave->getType() == "Voxel1Bit" || assetToSave->getType() == "Voxel8Bit")
    {
        std::shared_ptr<const BoxRegionAsset> hostBox;
        if (!contextRegionId.isEmpty())
        {
            hostBox = std::dynamic_pointer_cast<const BoxRegionAsset>(project.getAsset(contextRegionId));
        }
        else
        {
            std::vector<CADacomb::GUID> hostIds = RegionContentResolver::getHostRegionIds(project, assetGuid);
            for (const CADacomb::GUID& hostId : hostIds)
            {
                if (auto box = std::dynamic_pointer_cast<const BoxRegionAsset>(project.getAsset(hostId)))
                {
                    hostBox = box;
                    break;
                }
            }
        }

        bool saved = hostBox ? VoxelAssetSaver(hostBox->getBounds()).save(*assetToSave, destination) : VoxelAssetSaver().save(*assetToSave, destination);
        if (!saved)
        {
            outError = "Failed to save SVO asset: " + baseAsset->getName();
            return false;
        }
        return true;
    }

    AssetSaverFactory           factory;
    std::unique_ptr<AssetSaver> saver = factory.create(assetToSave->getType());
    if (!saver)
    {
        outError = "Unsupported asset type: " + assetToSave->getType();
        return false;
    }

    if (!saver->save(*assetToSave, destination))
    {
        outError = "Failed to save asset: " + baseAsset->getName();
        return false;
    }

    return true;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>
#include <vector>

TEST_CASE("AssetExporter/ExportsTriangulationAndHandlesMissingAsset")
{
    Project project;
    auto    tri   = std::make_unique<CADacomb::Triangulation>();
    tri->vertices = { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(1.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0) };
    tri->indices  = { 0, 1, 2 };
    auto asset    = std::make_shared<TriangulationAsset>();
    asset->setName("ExportTri");
    asset->setTriangulation(std::move(tri));
    project.addAsset(asset);

    std::vector<uint8_t>                                 captured;
    std::function<Polyglot::Node(const Polyglot::Node&)> dest = [&captured](const Polyglot::Node& data) -> Polyglot::Node
    {
        captured = data.asBinary();
        return Polyglot::Node();
    };

    std::string error;
    REQUIRE(AssetExporter::save(project, 0.0, asset->getId(), CADacomb::GUID(), Polyglot::Node(dest), error));
    CHECK_FALSE(captured.empty());
    CHECK(error.empty());

    std::string missingError;
    CHECK_FALSE(AssetExporter::save(project, 0.0, CADacomb::GUID::random(), CADacomb::GUID(), Polyglot::Node(dest), missingError));
    CHECK_FALSE(missingError.empty());
}
#endif
