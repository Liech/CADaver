#include "Geometry/Generator/Shape/Basic/GeneratePyramidCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

GeneratePyramidCommand::GeneratePyramidCommand() {}

GeneratePyramidCommand::~GeneratePyramidCommand() {}

std::string GeneratePyramidCommand::getType() const
{
    return "GeneratePyramid";
}

int GeneratePyramidCommand::getVersion() const
{
    return 1;
}

std::string GeneratePyramidCommand::getDescription() const
{
    return "Command: GeneratePyramid\n"
           "Version: 1\n"
           "Purpose: Generates a unit pyramid triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GeneratePyramid\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"assetName\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GeneratePyramid\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GeneratePyramidCommand::isReadOnly() const
{
    return false;
}

void GeneratePyramidCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    assetName = node["assetName"].asString();
}

Polyglot::Node GeneratePyramidCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::pyramid());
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

bool GeneratePyramidCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GeneratePyramidCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GeneratePyramidCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GeneratePyramidCommand::getUndoSize() const
{
    return sizeof(GeneratePyramidCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
