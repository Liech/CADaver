#include "Geometry/Generator/Shape/Complex/GenerateCubeWithHoleCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <algorithm>

GenerateCubeWithHoleCommand::GenerateCubeWithHoleCommand() {}

GenerateCubeWithHoleCommand::~GenerateCubeWithHoleCommand() {}

std::string GenerateCubeWithHoleCommand::getType() const
{
    return "GenerateCubeWithHole";
}

int GenerateCubeWithHoleCommand::getVersion() const
{
    return 1;
}

std::string GenerateCubeWithHoleCommand::getDescription() const
{
    return "Command: GenerateCubeWithHole\n"
           "Version: 1\n"
           "Purpose: Generates a cube with a cylindrical hole triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateCubeWithHole\",\n"
           "  \"version\": 1,\n"
           "  \"assetName\": <string>,\n"
           "  \"segments\": <int>,\n"
           "  \"holeRadius\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateCubeWithHole\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GenerateCubeWithHoleCommand::isReadOnly() const
{
    return false;
}

void GenerateCubeWithHoleCommand::setInput(const Polyglot::Node& node)
{
    assetGuid  = CADacomb::GUID(node["assetGuid"].asString());
    assetName  = node["assetName"].asString();
    segments   = static_cast<size_t>(std::max(3, node["segments"].asInt()));
    holeRadius = static_cast<float>(node["holeRadius"].asDouble());
}

Polyglot::Node GenerateCubeWithHoleCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::cubeWithHole(segments, holeRadius));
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

bool GenerateCubeWithHoleCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GenerateCubeWithHoleCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GenerateCubeWithHoleCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GenerateCubeWithHoleCommand::getUndoSize() const
{
    return sizeof(GenerateCubeWithHoleCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
