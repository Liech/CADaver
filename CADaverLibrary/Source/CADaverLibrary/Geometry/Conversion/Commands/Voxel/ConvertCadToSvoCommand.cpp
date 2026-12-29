#include "Geometry/Conversion/Commands/Voxel/ConvertCadToSvoCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "Core/Database/Database.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"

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

bool ConvertCadToSvoCommand::isReadOnly() const
{
    return false;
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

Polyglot::Node ConvertCadToSvoCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(1, "Converting CAD to SVO");

    auto baseAsset = database.getProject().getAsset(assetGuid);
    if (!baseAsset || bar.isCanceled())
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto cadAsset = std::dynamic_pointer_cast<CadAsset>(baseAsset);
    if (!cadAsset || bar.isCanceled())
    {
        return createErrorResponse("NotCadAsset", "Asset is not a CadAsset");
    }

    assetTransformation = baseAsset->getWorldTransform();

    auto svoAsset = AssetConverter::cadToSvo(*cadAsset, precision, dimension);
    if (!svoAsset || bar.isCanceled())
    {
        return createErrorResponse("ConversionFailed", "Failed to convert CAD asset to SVO");
    }

    bar.addProgress(1);

    svoAsset->setId(resultAssetGuid);
    database.getProject().addAsset(svoAsset);
    database.getProject().setAssetTransformation(svoAsset->getId(), assetTransformation);
    createdAsset = svoAsset;

    if (deleteOrigin)
    {
        originAsset = baseAsset;
        database.getProject().removeAsset(assetGuid);
    }

    return createResponse({
      { "assetGuid", svoAsset->getId().toString() }
    });
}

bool ConvertCadToSvoCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void ConvertCadToSvoCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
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
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        database.getProject().setAssetTransformation(createdAsset->getId(), assetTransformation);
    }
}

size_t ConvertCadToSvoCommand::getUndoSize() const
{
    size_t size = sizeof(ConvertCadToSvoCommand);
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
