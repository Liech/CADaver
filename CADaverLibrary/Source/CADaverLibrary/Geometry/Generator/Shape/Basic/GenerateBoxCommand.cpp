#include "Geometry/Generator/Shape/Basic/GenerateBoxCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

GenerateBoxCommand::GenerateBoxCommand() {}

GenerateBoxCommand::~GenerateBoxCommand() {}

std::string GenerateBoxCommand::getType() const
{
    return "GenerateBox";
}

int GenerateBoxCommand::getVersion() const
{
    return 1;
}

std::string GenerateBoxCommand::getDescription() const
{
    return "Command: GenerateBox\n"
           "Version: 1\n"
           "Purpose: Generates a parametric box triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateBox\",\n"
           "  \"version\": 1,\n"
           "  \"assetName\": <string>,\n"
           "  \"width\": <number>,\n"
           "  \"depth\": <number>,\n"
           "  \"height\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateBox\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GenerateBoxCommand::isReadOnly() const
{
    return false;
}

void GenerateBoxCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    assetName = node["assetName"].asString();
    width     = static_cast<float>(node["width"].asDouble());
    depth     = static_cast<float>(node["depth"].asDouble());
    height    = static_cast<float>(node["height"].asDouble());
}

Polyglot::Node GenerateBoxCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::box(width, depth, height));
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

bool GenerateBoxCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GenerateBoxCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GenerateBoxCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GenerateBoxCommand::getUndoSize() const
{
    return sizeof(GenerateBoxCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
