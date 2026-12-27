#include "Geometry/Generator/Shape/Basic/GenerateCubeCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

GenerateCubeCommand::GenerateCubeCommand() {}

GenerateCubeCommand::~GenerateCubeCommand() {}

std::string GenerateCubeCommand::getType() const
{
    return "GenerateCube";
}

int GenerateCubeCommand::getVersion() const
{
    return 1;
}

std::string GenerateCubeCommand::getDescription() const
{
    return "Command: GenerateCube\n"
           "Version: 1\n"
           "Purpose: Generates a unit cube triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateCube\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"assetName\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateCube\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GenerateCubeCommand::isReadOnly() const
{
    return false;
}

void GenerateCubeCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    assetName = node["assetName"].asString();
}

Polyglot::Node GenerateCubeCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::cube());
    bar.addProgress(1);

    auto triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setId(assetGuid);
    triAsset->setName(assetName);
    triAsset->setTriangulation(std::move(tri));

    database.getProject().addAsset(triAsset);
    createdAsset = triAsset;
    bar.addProgress(1);

    return createResponse({
      { "assetGuid", triAsset->getId().toString() }
    });
}

bool GenerateCubeCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GenerateCubeCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GenerateCubeCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GenerateCubeCommand::getUndoSize() const
{
    return sizeof(GenerateCubeCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
