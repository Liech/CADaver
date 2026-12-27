#include "Geometry/Generator/Shape/Complex/GenerateOctahedronCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

GenerateOctahedronCommand::GenerateOctahedronCommand() {}

GenerateOctahedronCommand::~GenerateOctahedronCommand() {}

std::string GenerateOctahedronCommand::getType() const
{
    return "GenerateOctahedron";
}

int GenerateOctahedronCommand::getVersion() const
{
    return 1;
}

std::string GenerateOctahedronCommand::getDescription() const
{
    return "Command: GenerateOctahedron\n"
           "Version: 1\n"
           "Purpose: Generates a parametric octahedron triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateOctahedron\",\n"
           "  \"version\": 1,\n"
           "  \"assetName\": <string>,\n"
           "  \"radius\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateOctahedron\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GenerateOctahedronCommand::isReadOnly() const
{
    return false;
}

void GenerateOctahedronCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    assetName = node["assetName"].asString();
    radius    = static_cast<float>(node["radius"].asDouble());
}

Polyglot::Node GenerateOctahedronCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::octahedron(radius));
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

bool GenerateOctahedronCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GenerateOctahedronCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GenerateOctahedronCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GenerateOctahedronCommand::getUndoSize() const
{
    return sizeof(GenerateOctahedronCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
