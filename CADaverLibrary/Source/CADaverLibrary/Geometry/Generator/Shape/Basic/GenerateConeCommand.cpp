#include "Geometry/Generator/Shape/Basic/GenerateConeCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <algorithm>

GenerateConeCommand::GenerateConeCommand() {}

GenerateConeCommand::~GenerateConeCommand() {}

std::string GenerateConeCommand::getType() const
{
    return "GenerateCone";
}

int GenerateConeCommand::getVersion() const
{
    return 1;
}

std::string GenerateConeCommand::getDescription() const
{
    return "Command: GenerateCone\n"
           "Version: 1\n"
           "Purpose: Generates a parametric cone triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateCone\",\n"
           "  \"version\": 1,\n"
           "  \"assetName\": <string>,\n"
           "  \"segments\": <int>,\n"
           "  \"radius\": <number>,\n"
           "  \"height\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateCone\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GenerateConeCommand::isReadOnly() const
{
    return false;
}

void GenerateConeCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    assetName = node["assetName"].asString();
    segments  = static_cast<size_t>(std::max(3, node["segments"].asInt()));
    radius    = static_cast<float>(node["radius"].asDouble());
    height    = static_cast<float>(node["height"].asDouble());
}

Polyglot::Node GenerateConeCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::cone(segments, radius, height));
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

bool GenerateConeCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GenerateConeCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GenerateConeCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GenerateConeCommand::getUndoSize() const
{
    return sizeof(GenerateConeCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
