#include "Geometry/Generator/Shape/Basic/GenerateTorusCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <algorithm>

GenerateTorusCommand::GenerateTorusCommand() {}

GenerateTorusCommand::~GenerateTorusCommand() {}

std::string GenerateTorusCommand::getType() const
{
    return "GenerateTorus";
}

int GenerateTorusCommand::getVersion() const
{
    return 1;
}

std::string GenerateTorusCommand::getDescription() const
{
    return "Command: GenerateTorus\n"
           "Version: 1\n"
           "Purpose: Generates a parametric torus triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateTorus\",\n"
           "  \"version\": 1,\n"
           "  \"assetName\": <string>,\n"
           "  \"majorSegments\": <int>,\n"
           "  \"minorSegments\": <int>,\n"
           "  \"majorRadius\": <number>,\n"
           "  \"minorRadius\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateTorus\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GenerateTorusCommand::isReadOnly() const
{
    return false;
}

void GenerateTorusCommand::setInput(const Polyglot::Node& node)
{
    assetGuid     = CADacomb::GUID(node["assetGuid"].asString());
    assetName     = node["assetName"].asString();
    majorSegments = static_cast<size_t>(std::max(3, node["majorSegments"].asInt()));
    minorSegments = static_cast<size_t>(std::max(3, node["minorSegments"].asInt()));
    majorRadius   = static_cast<float>(node["majorRadius"].asDouble());
    minorRadius   = static_cast<float>(node["minorRadius"].asDouble());
}

Polyglot::Node GenerateTorusCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::torus(majorSegments, minorSegments, majorRadius, minorRadius));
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

bool GenerateTorusCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GenerateTorusCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GenerateTorusCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GenerateTorusCommand::getUndoSize() const
{
    return sizeof(GenerateTorusCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
