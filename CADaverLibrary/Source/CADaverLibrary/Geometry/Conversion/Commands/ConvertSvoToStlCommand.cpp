#include "Geometry/Conversion/Commands/ConvertSvoToStlCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"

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

bool ConvertSvoToStlCommand::isReadOnly() const
{
    return false;
}

std::vector<AssetAccessRequest> ConvertSvoToStlCommand::getRequiredAssets(const Database&) const
{
    return { AssetAccessRequest(assetGuid, deleteOrigin ? AssetAccessMode::ExclusiveWrite : AssetAccessMode::SharedRead) };
}

void ConvertSvoToStlCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    targetDepth     = node["targetDepth"].asInt();
    deleteOrigin    = node["deleteOrigin"].asBool();
}

Polyglot::Node ConvertSvoToStlCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(1, "Converting SVO to STL");

    auto baseAsset = database.getProject().getAsset(assetGuid);
    if (!baseAsset || bar.isCanceled())
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto voxelAsset = std::dynamic_pointer_cast<VoxelAsset1Bit>(baseAsset);
    if (!voxelAsset || bar.isCanceled())
    {
        return createErrorResponse("NotVoxelAsset", "Asset is not a VoxelAsset");
    }

    assetTransformation = baseAsset->getWorldTransform();

    auto stlAsset = AssetConverter::svoToStlBlocky(*voxelAsset, targetDepth);
    if (!stlAsset || bar.isCanceled())
    {
        return createErrorResponse("ConversionFailed", "Failed to convert SVO asset to STL");
    }

    bar.addProgress(1);

    stlAsset->setId(resultAssetGuid);
    database.getProject().addAsset(stlAsset);
    database.getProject().setAssetTransformation(stlAsset->getId(), assetTransformation);
    createdAsset = stlAsset;

    if (deleteOrigin)
    {
        originAsset = baseAsset;
        database.getProject().removeAsset(assetGuid);
    }

    return createResponse({
      { "assetGuid", stlAsset->getId().toString() }
    });
}

bool ConvertSvoToStlCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void ConvertSvoToStlCommand::undo(Database& database)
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
