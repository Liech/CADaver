#include "Geometry/Generator/Shape/Complex/GenerateLBracketCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

GenerateLBracketCommand::GenerateLBracketCommand() {}

GenerateLBracketCommand::~GenerateLBracketCommand() {}

std::string GenerateLBracketCommand::getType() const
{
    return "GenerateLBracket";
}

int GenerateLBracketCommand::getVersion() const
{
    return 1;
}

std::string GenerateLBracketCommand::getDescription() const
{
    return "Command: GenerateLBracket\n"
           "Version: 1\n"
           "Purpose: Generates a parametric L-bracket triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateLBracket\",\n"
           "  \"version\": 1,\n"
           "  \"assetName\": <string>,\n"
           "  \"length\": <number>,\n"
           "  \"width\": <number>,\n"
           "  \"height\": <number>,\n"
           "  \"thickness\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateLBracket\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GenerateLBracketCommand::isReadOnly() const
{
    return false;
}

void GenerateLBracketCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    assetName = node["assetName"].asString();
    length    = static_cast<float>(node["length"].asDouble());
    width     = static_cast<float>(node["width"].asDouble());
    height    = static_cast<float>(node["height"].asDouble());
    thickness = static_cast<float>(node["thickness"].asDouble());
}

Polyglot::Node GenerateLBracketCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::lBracket(length, width, height, thickness));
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

bool GenerateLBracketCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GenerateLBracketCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GenerateLBracketCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GenerateLBracketCommand::getUndoSize() const
{
    return sizeof(GenerateLBracketCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
