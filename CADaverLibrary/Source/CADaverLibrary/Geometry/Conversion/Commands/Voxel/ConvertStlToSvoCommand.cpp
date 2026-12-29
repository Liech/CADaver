#include "Geometry/Conversion/Commands/Voxel/ConvertStlToSvoCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"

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
           "  \"dimension\": <uint> (optional, default: 64),\n"
           "  \"deleteOrigin\": <bool> (optional, default: false)\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertStlToSvo\",\n"
           "  \"version\": 1,\n"
           "  \"status\": \"Success\" | \"AssetNotFound\" | \"NotTriangulationAsset\" | \"ConversionFailed\",\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool ConvertStlToSvoCommand::isReadOnly() const
{
    return false;
}

std::vector<AssetAccessRequest> ConvertStlToSvoCommand::getRequiredAssets(const Database&) const
{
    return { AssetAccessRequest(assetGuid, deleteOrigin ? AssetAccessMode::ExclusiveWrite : AssetAccessMode::SharedRead) };
}

void ConvertStlToSvoCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    dimension       = static_cast<uint32_t>(node["dimension"].asInt());
    deleteOrigin    = node["deleteOrigin"].asBool();
}

Polyglot::Node ConvertStlToSvoCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(1, "Converting STL to SVO");

    auto baseAsset = database.getProject().getAsset(assetGuid);
    if (!baseAsset || bar.isCanceled())
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto triAsset = std::dynamic_pointer_cast<TriangulationAsset>(baseAsset);
    if (!triAsset || bar.isCanceled())
    {
        return createErrorResponse("NotTriangulationAsset", "Asset is not a TriangulationAsset");
    }

    assetTransformation = baseAsset->getWorldTransform();

    auto svoAsset = AssetConverter::stlToSvo(*triAsset, dimension);
    if (!svoAsset || bar.isCanceled())
    {
        return createErrorResponse("ConversionFailed", "Failed to convert STL asset to SVO");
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

bool ConvertStlToSvoCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void ConvertStlToSvoCommand::undo(Database& database)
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

void ConvertStlToSvoCommand::redo(Database& database)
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

size_t ConvertStlToSvoCommand::getUndoSize() const
{
    size_t size = sizeof(ConvertStlToSvoCommand);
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
