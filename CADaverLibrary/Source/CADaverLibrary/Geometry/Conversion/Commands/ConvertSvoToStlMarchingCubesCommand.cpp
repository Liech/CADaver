#include "Geometry/Conversion/Commands/ConvertSvoToStlMarchingCubesCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Region/BoxRegionAsset.h"
#include "Region/RegionContentResolver.h"
#include <stdexcept>

ConvertSvoToStlMarchingCubesCommand::ConvertSvoToStlMarchingCubesCommand() {}

ConvertSvoToStlMarchingCubesCommand::~ConvertSvoToStlMarchingCubesCommand() {}

std::string ConvertSvoToStlMarchingCubesCommand::getType() const
{
    return "ConvertSvoToStlMarchingCubes";
}

int ConvertSvoToStlMarchingCubesCommand::getVersion() const
{
    return 1;
}

std::string ConvertSvoToStlMarchingCubesCommand::getDescription() const
{
    return "Command: ConvertSvoToStlMarchingCubes\n"
           "Version: 1\n"
           "Purpose: Converts a volumetric SVO asset to a triangulation STL asset using Marching Cubes.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertSvoToStlMarchingCubes\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"resultAssetGuid\": <string>,\n"
           "  \"targetDepth\": <int>,\n"
           "  \"deleteOrigin\": <bool>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertSvoToStlMarchingCubes\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

std::vector<AssetAccessRequest> ConvertSvoToStlMarchingCubesCommand::getRequiredAssets(const Database& database) const
{
    std::vector<AssetAccessRequest> requests = { AssetAccessRequest(assetGuid, deleteOrigin ? AssetAccessMode::ExclusiveWrite : AssetAccessMode::SharedRead) };
    if (!regionGuid.isEmpty())
    {
        requests.emplace_back(regionGuid, AssetAccessMode::SharedRead);
    }
    else
    {
        std::vector<CADacomb::GUID> hosts = RegionContentResolver::getHostRegionIds(database.getProject(), assetGuid);
        if (!hosts.empty())
        {
            requests.emplace_back(hosts.front(), AssetAccessMode::SharedRead);
        }
    }
    return requests;
}

void ConvertSvoToStlMarchingCubesCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    regionGuid      = CADacomb::GUID(node["regionGuid"].asString());
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    targetDepth     = node["targetDepth"].asInt();
    deleteOrigin    = node["deleteOrigin"].asBool();
}

void ConvertSvoToStlMarchingCubesCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(1, "Converting SVO to STL (Marching Cubes)");

    Project& project   = database.getProject();
    auto     baseAsset = project.getAsset(assetGuid);
    if (!baseAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("AssetNotFound") + ": " + ("Asset not found: " + assetGuid.toString()));
    }

    auto voxelAsset = std::dynamic_pointer_cast<Voxel1BitResource>(baseAsset);
    if (!voxelAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("NotVoxelAsset") + ": " + ("Asset is not a Voxel1BitResource"));
    }

    hostRegionIds                = RegionContentResolver::getHostRegionIds(project, assetGuid);
    CADacomb::GUID  targetHostId = !regionGuid.isEmpty() ? regionGuid : (hostRegionIds.empty() ? CADacomb::GUID() : hostRegionIds.front());
    CADacomb::AABB3 bounds(glm::dvec3(0.0), glm::dvec3(static_cast<double>(voxelAsset->getDimension())));
    assetTransformation = glm::dmat4(1.0);
    if (!targetHostId.isEmpty())
    {
        if (auto box = std::dynamic_pointer_cast<const BoxRegionAsset>(project.getAsset(targetHostId)))
        {
            bounds              = box->getBounds();
            assetTransformation = box->getWorldTransform();
        }
    }

    auto stlAsset = AssetConverter::svoToStlMarchingCubes(*voxelAsset, bounds, targetDepth);
    if (!stlAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("ConversionFailed") + ": " + ("Failed to convert SVO asset to STL using Marching Cubes"));
    }

    bar.addProgress(1);

    stlAsset->setId(resultAssetGuid);
    project.addAsset(stlAsset);
    project.setAssetTransformation(stlAsset->getId(), assetTransformation);
    createdAsset = stlAsset;

    if (deleteOrigin)
    {
        originAsset = baseAsset;
        project.removeAsset(assetGuid);
    }

    return;
}

bool ConvertSvoToStlMarchingCubesCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void ConvertSvoToStlMarchingCubesCommand::undo(Database& database)
{
    Project& project = database.getProject();
    if (createdAsset)
    {
        project.removeAsset(createdAsset->getId());
    }
    if (deleteOrigin && originAsset)
    {
        project.addAsset(originAsset);
        for (const CADacomb::GUID& hostId : hostRegionIds)
        {
            project.linkResource(hostId, originAsset->getId(), "Volume");
        }
    }
}

void ConvertSvoToStlMarchingCubesCommand::redo(Database& database)
{
    if (deleteOrigin && originAsset)
    {
        database.getProject().removeAsset(originAsset->getId());
    }
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        database.getProject().setAssetTransformation(createdAsset->getId(), assetTransformation);
    }
}

size_t ConvertSvoToStlMarchingCubesCommand::getUndoSize() const
{
    size_t size = sizeof(ConvertSvoToStlMarchingCubesCommand);
    if (originAsset)
    {
        size += originAsset->getSizeInBytes();
    }
    if (createdAsset)
    {
        size += createdAsset->getSizeInBytes();
    }
    return size;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/Volume/SVO/SVO.h"
#include "Polyglot/Node.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConvertSvoToStlMarchingCubesCommand/ConvertsAndUndoes")
{
    Database database;
    auto     box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(8.0)));
    database.getProject().addAsset(box);

    auto voxel = std::make_shared<Voxel1BitResource>();
    voxel->setName("Box.cadacombsvo");
    auto svo = std::make_unique<CADacomb::SVO<bool>>(8, false);
    for (int z = 2; z < 6; z++)
    {
        for (int y = 2; y < 6; y++)
        {
            for (int x = 2; x < 6; x++)
            {
                svo->setVoxel(glm::ivec3(x, y, z), true);
            }
        }
    }
    voxel->setSVO(std::move(svo));
    database.getProject().addAsset(voxel);
    REQUIRE(database.getProject().linkResource(box->getId(), voxel->getId(), "Volume"));

    CADacomb::GUID                      createdGuid = CADacomb::GUID::random();
    ConvertSvoToStlMarchingCubesCommand cmd;
    cmd.setInput(Polyglot::Node({
      {       "assetGuid", voxel->getId().toString() },
      {      "regionGuid",   box->getId().toString() },
      { "resultAssetGuid",    createdGuid.toString() },
      {     "targetDepth",                        -1 },
      {    "deleteOrigin",                     false }
    }));

    REQUIRE_NOTHROW(cmd.execute(database));
    auto created = std::dynamic_pointer_cast<TriangulationAsset>(database.getProject().getAsset(createdGuid));
    REQUIRE(created != nullptr);
    const auto& tri = created->getTriangulation();
    CHECK(tri.vertices.size() > 0);
    CHECK(tri.indices.size() > 0);

    glm::dvec3 center(4.0, 4.0, 4.0);
    size_t     outwardCount = 0;
    size_t     faceCount    = tri.indices.size() / 3;
    for (size_t f = 0; f < faceCount; f++)
    {
        const glm::dvec3& v0       = tri.vertices[tri.indices[f * 3 + 0]];
        const glm::dvec3& v1       = tri.vertices[tri.indices[f * 3 + 1]];
        const glm::dvec3& v2       = tri.vertices[tri.indices[f * 3 + 2]];
        glm::dvec3        centroid = (v0 + v1 + v2) / 3.0;
        glm::dvec3        normal   = glm::cross(v1 - v0, v2 - v0);
        if (glm::dot(normal, centroid - center) > 0.0)
        {
            outwardCount++;
        }
    }
    CHECK(outwardCount == faceCount);

    cmd.undo(database);
    CHECK(database.getProject().getAsset(createdGuid) == nullptr);

    cmd.redo(database);
    CHECK(database.getProject().getAsset(createdGuid) != nullptr);
}
#endif
