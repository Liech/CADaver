#include "Geometry/Conversion/Commands/Voxel/ConvertCadToSvoCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "Core/Database/Database.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Region/BoxRegionAsset.h"
#include <stdexcept>

ConvertCadToSvoCommand::ConvertCadToSvoCommand() {}

ConvertCadToSvoCommand::~ConvertCadToSvoCommand() {}

std::string ConvertCadToSvoCommand::getType() const
{
    return "ConvertCadToSvo";
}

int ConvertCadToSvoCommand::getVersion() const
{
    return 1;
}

std::string ConvertCadToSvoCommand::getDescription() const
{
    return "Command: ConvertCadToSvo\n"
           "Version: 1\n"
           "Purpose: Converts a CAD asset to a volumetric SVO asset via triangulation.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertCadToSvo\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"resultAssetGuid\": <string>,\n"
           "  \"precision\": <double> (optional, default: 0.1),\n"
           "  \"dimension\": <uint> (optional, default: 64),\n"
           "  \"deleteOrigin\": <bool> (optional, default: false)\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertCadToSvo\",\n"
           "  \"version\": 1,\n"
           "  \"status\": \"Success\" | \"AssetNotFound\" | \"NotCadAsset\" | \"ConversionFailed\",\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

std::vector<AssetAccessRequest> ConvertCadToSvoCommand::getRequiredAssets(const Database&) const
{
    return { AssetAccessRequest(assetGuid, deleteOrigin ? AssetAccessMode::ExclusiveWrite : AssetAccessMode::SharedRead) };
}

void ConvertCadToSvoCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    precision       = node["precision"].asDouble();
    dimension       = static_cast<uint32_t>(node["dimension"].asInt());
    deleteOrigin    = node["deleteOrigin"].asBool();
}

void ConvertCadToSvoCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(1, "Converting CAD to SVO");

    auto baseAsset = database.getProject().getAsset(assetGuid);
    if (!baseAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("AssetNotFound") + ": " + ("Asset not found: " + assetGuid.toString()));
    }

    auto cadAsset = std::dynamic_pointer_cast<CadAsset>(baseAsset);
    if (!cadAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("NotCadAsset") + ": " + ("Asset is not a CadAsset"));
    }

    assetTransformation = baseAsset->getWorldTransform();

    CADacomb::AABB3 outBounds;
    auto            svoResource = AssetConverter::cadToSvo(*cadAsset, outBounds, precision, dimension);
    if (!svoResource || bar.isCanceled())
    {
        throw std::runtime_error(std::string("ConversionFailed") + ": " + ("Failed to convert CAD asset to SVO"));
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

    if (deleteOrigin)
    {
        originAsset = baseAsset;
        project.removeAsset(assetGuid);
    }

    return;
}

bool ConvertCadToSvoCommand::isUndoable() const
{
    return createdRegion != nullptr && createdResource != nullptr;
}

void ConvertCadToSvoCommand::undo(Database& database)
{
    if (createdResource)
    {
        database.getProject().removeAsset(createdResource->getId());
    }
    if (createdRegion)
    {
        database.getProject().removeAsset(createdRegion->getId());
    }
    if (deleteOrigin && originAsset)
    {
        database.getProject().addAsset(originAsset);
        database.getProject().setAssetTransformation(originAsset->getId(), assetTransformation);
    }
}

void ConvertCadToSvoCommand::redo(Database& database)
{
    if (deleteOrigin && originAsset)
    {
        database.getProject().removeAsset(originAsset->getId());
    }
    if (createdRegion && createdResource)
    {
        Project& project = database.getProject();
        project.addAsset(createdRegion);
        project.addAsset(createdResource);
        project.setAssetTransformation(createdRegion->getId(), assetTransformation);
        project.linkResource(createdRegion->getId(), createdResource->getId(), "Volume");
    }
}

size_t ConvertCadToSvoCommand::getUndoSize() const
{
    size_t size = sizeof(ConvertCadToSvoCommand);
    if (originAsset)
    {
        size += originAsset->getSizeInBytes();
    }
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
