#include "Geometry/Conversion/Commands/Voxel/ConvertStlToSvoCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Region/BoxRegionAsset.h"
#include <stdexcept>

ConvertStlToSvoCommand::ConvertStlToSvoCommand() {}

ConvertStlToSvoCommand::~ConvertStlToSvoCommand() {}

std::string ConvertStlToSvoCommand::getType() const
{
    return "ConvertStlToSvo";
}

int ConvertStlToSvoCommand::getVersion() const
{
    return 1;
}

std::string ConvertStlToSvoCommand::getDescription() const
{
    return "Command: ConvertStlToSvo\n"
           "Version: 1\n"
           "Purpose: Converts a triangulation STL asset to a volumetric SVO asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertStlToSvo\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"resultAssetGuid\": <string>,\n"
           "  \"dimension\": <uint> (optional, default: 64)\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertStlToSvo\",\n"
           "  \"version\": 1,\n"
           "  \"status\": \"Success\" | \"AssetNotFound\" | \"NotTriangulationAsset\" | \"ConversionFailed\",\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

std::vector<AssetAccessRequest> ConvertStlToSvoCommand::getRequiredAssets(const Database&) const
{
    return { AssetAccessRequest(assetGuid, AssetAccessMode::SharedRead) };
}

void ConvertStlToSvoCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    dimension       = static_cast<uint32_t>(node["dimension"].asInt());
}

void ConvertStlToSvoCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(1, "Converting STL to SVO");

    auto baseAsset = database.getProject().getAsset(assetGuid);
    if (!baseAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("AssetNotFound") + ": " + ("Asset not found: " + assetGuid.toString()));
    }

    auto triAsset = std::dynamic_pointer_cast<TriangulationAsset>(baseAsset);
    if (!triAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("NotTriangulationAsset") + ": " + ("Asset is not a TriangulationAsset"));
    }

    assetTransformation = baseAsset->getWorldTransform();

    CADacomb::AABB3 outBounds;
    auto            svoResource = AssetConverter::stlToSvo(*triAsset, outBounds, dimension);
    if (!svoResource || bar.isCanceled())
    {
        throw std::runtime_error(std::string("ConversionFailed") + ": " + ("Failed to convert STL asset to SVO"));
    }

    bar.addProgress(1);

    auto boxRegion = std::make_shared<BoxRegionAsset>();
    boxRegion->setId(resultAssetGuid);
    boxRegion->setName(svoResource->getName());
    boxRegion->setBounds(outBounds);

    Project& project = database.getProject();
    project.addAsset(boxRegion);
    project.addAsset(svoResource);
    project.setAssetTransformation(boxRegion->getId(), assetTransformation);
    project.linkResource(boxRegion->getId(), svoResource->getId(), "Volume");

    createdRegion   = boxRegion;
    createdResource = svoResource;

    return;
}

bool ConvertStlToSvoCommand::isUndoable() const
{
    return createdRegion != nullptr && createdResource != nullptr;
}

void ConvertStlToSvoCommand::undo(Database& database)
{
    if (createdResource)
    {
        database.getProject().removeAsset(createdResource->getId());
    }
    if (createdRegion)
    {
        database.getProject().removeAsset(createdRegion->getId());
    }
}

void ConvertStlToSvoCommand::redo(Database& database)
{
    if (createdRegion && createdResource)
    {
        Project& project = database.getProject();
        project.addAsset(createdRegion);
        project.addAsset(createdResource);
        project.setAssetTransformation(createdRegion->getId(), assetTransformation);
        project.linkResource(createdRegion->getId(), createdResource->getId(), "Volume");
    }
}

size_t ConvertStlToSvoCommand::getUndoSize() const
{
    size_t size = sizeof(ConvertStlToSvoCommand);
    if (createdRegion)
    {
        size += createdRegion->getSizeInBytes();
    }
    if (createdResource)
    {
        size += createdResource->getSizeInBytes();
    }
    return size;
}
