#include "Geometry/Generator/Shape/Complex/GenerateSteppedBlockCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

GenerateSteppedBlockCommand::GenerateSteppedBlockCommand() {}

GenerateSteppedBlockCommand::~GenerateSteppedBlockCommand() {}

std::string GenerateSteppedBlockCommand::getType() const
{
    return "GenerateSteppedBlock";
}

int GenerateSteppedBlockCommand::getVersion() const
{
    return 1;
}

std::string GenerateSteppedBlockCommand::getDescription() const
{
    return "Command: GenerateSteppedBlock\n"
           "Version: 1\n"
           "Purpose: Generates a parametric stepped block triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateSteppedBlock\",\n"
           "  \"version\": 1,\n"
           "  \"assetName\": <string>,\n"
           "  \"length\": <number>,\n"
           "  \"width\": <number>,\n"
           "  \"height\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateSteppedBlock\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GenerateSteppedBlockCommand::isReadOnly() const
{
    return false;
}

void GenerateSteppedBlockCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    assetName = node["assetName"].asString();
    length    = static_cast<float>(node["length"].asDouble());
    width     = static_cast<float>(node["width"].asDouble());
    height    = static_cast<float>(node["height"].asDouble());
}

Polyglot::Node GenerateSteppedBlockCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::steppedBlock(length, width, height));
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

bool GenerateSteppedBlockCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GenerateSteppedBlockCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GenerateSteppedBlockCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GenerateSteppedBlockCommand::getUndoSize() const
{
    return sizeof(GenerateSteppedBlockCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
