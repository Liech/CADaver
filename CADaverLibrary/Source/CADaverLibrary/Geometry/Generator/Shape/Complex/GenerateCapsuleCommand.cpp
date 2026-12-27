#include "Geometry/Generator/Shape/Complex/GenerateCapsuleCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <algorithm>

GenerateCapsuleCommand::GenerateCapsuleCommand() {}

GenerateCapsuleCommand::~GenerateCapsuleCommand() {}

std::string GenerateCapsuleCommand::getType() const
{
    return "GenerateCapsule";
}

int GenerateCapsuleCommand::getVersion() const
{
    return 1;
}

std::string GenerateCapsuleCommand::getDescription() const
{
    return "Command: GenerateCapsule\n"
           "Version: 1\n"
           "Purpose: Generates a parametric capsule triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateCapsule\",\n"
           "  \"version\": 1,\n"
           "  \"assetName\": <string>,\n"
           "  \"segments\": <int>,\n"
           "  \"rings\": <int>,\n"
           "  \"radius\": <number>,\n"
           "  \"height\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateCapsule\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GenerateCapsuleCommand::isReadOnly() const
{
    return false;
}

void GenerateCapsuleCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    assetName = node["assetName"].asString();
    segments  = static_cast<size_t>(std::max(3, node["segments"].asInt()));
    rings     = static_cast<size_t>(std::max(2, node["rings"].asInt()));
    radius    = static_cast<float>(node["radius"].asDouble());
    height    = static_cast<float>(node["height"].asDouble());
}

Polyglot::Node GenerateCapsuleCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::capsule(segments, rings, radius, height));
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

bool GenerateCapsuleCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GenerateCapsuleCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GenerateCapsuleCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GenerateCapsuleCommand::getUndoSize() const
{
    return sizeof(GenerateCapsuleCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
