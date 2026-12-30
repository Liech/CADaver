#include "Geometry/Conversion/Commands/ConvertSvoToStlCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Region/BoxRegionAsset.h"
#include "Region/RegionContentResolver.h"
#include <stdexcept>

ConvertSvoToStlCommand::ConvertSvoToStlCommand() {}

ConvertSvoToStlCommand::~ConvertSvoToStlCommand() {}

std::string ConvertSvoToStlCommand::getType() const
{
    return "ConvertSvoToStl";
}

int ConvertSvoToStlCommand::getVersion() const
{
    return 1;
}

std::string ConvertSvoToStlCommand::getDescription() const
{
    return "Command: ConvertSvoToStl\n"
           "Version: 1\n"
           "Purpose: Converts a volumetric SVO asset to a blocky triangulation STL asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertSvoToStl\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"resultAssetGuid\": <string>,\n"
           "  \"targetDepth\": <int> (optional, default: -1 for leaf depth),\n"
           "  \"deleteOrigin\": <bool> (optional, default: false)\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertSvoToStl\",\n"
           "  \"version\": 1,\n"
           "  \"status\": \"Success\" | \"AssetNotFound\" | \"NotVoxelAsset\" | \"ConversionFailed\",\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

std::vector<AssetAccessRequest> ConvertSvoToStlCommand::getRequiredAssets(const Database& database) const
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

void ConvertSvoToStlCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    regionGuid      = CADacomb::GUID(node["regionGuid"].asString());
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    targetDepth     = node["targetDepth"].asInt();
    deleteOrigin    = node["deleteOrigin"].asBool();
}

void ConvertSvoToStlCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(1, "Converting SVO to STL");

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

    auto stlAsset = AssetConverter::svoToStlBlocky(*voxelAsset, bounds, targetDepth);
    if (!stlAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("ConversionFailed") + ": " + ("Failed to convert SVO asset to STL"));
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

bool ConvertSvoToStlCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void ConvertSvoToStlCommand::undo(Database& database)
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

void ConvertSvoToStlCommand::redo(Database& database)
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

size_t ConvertSvoToStlCommand::getUndoSize() const
{
    size_t size = sizeof(ConvertSvoToStlCommand);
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
