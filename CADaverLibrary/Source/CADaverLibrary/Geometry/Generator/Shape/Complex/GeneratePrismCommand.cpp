#include "Geometry/Generator/Shape/Complex/GeneratePrismCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <algorithm>

GeneratePrismCommand::GeneratePrismCommand() {}

GeneratePrismCommand::~GeneratePrismCommand() {}

std::string GeneratePrismCommand::getType() const
{
    return "GeneratePrism";
}

int GeneratePrismCommand::getVersion() const
{
    return 1;
}

std::string GeneratePrismCommand::getDescription() const
{
    return "Command: GeneratePrism\n"
           "Version: 1\n"
           "Purpose: Generates a parametric prism triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GeneratePrism\",\n"
           "  \"version\": 1,\n"
           "  \"assetName\": <string>,\n"
           "  \"sides\": <int>,\n"
           "  \"radius\": <number>,\n"
           "  \"height\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GeneratePrism\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GeneratePrismCommand::isReadOnly() const
{
    return false;
}

void GeneratePrismCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    assetName = node["assetName"].asString();
    sides     = static_cast<size_t>(std::max(3, node["sides"].asInt()));
    radius    = static_cast<float>(node["radius"].asDouble());
    height    = static_cast<float>(node["height"].asDouble());
}

Polyglot::Node GeneratePrismCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::prism(sides, radius, height));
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

bool GeneratePrismCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GeneratePrismCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GeneratePrismCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GeneratePrismCommand::getUndoSize() const
{
    return sizeof(GeneratePrismCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
