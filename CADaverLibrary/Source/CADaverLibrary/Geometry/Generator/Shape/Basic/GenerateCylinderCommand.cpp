#include "Geometry/Generator/Shape/Basic/GenerateCylinderCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <algorithm>

GenerateCylinderCommand::GenerateCylinderCommand() {}

GenerateCylinderCommand::~GenerateCylinderCommand() {}

std::string GenerateCylinderCommand::getType() const
{
    return "GenerateCylinder";
}

int GenerateCylinderCommand::getVersion() const
{
    return 1;
}

std::string GenerateCylinderCommand::getDescription() const
{
    return "Command: GenerateCylinder\n"
           "Version: 1\n"
           "Purpose: Generates a parametric cylinder triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateCylinder\",\n"
           "  \"version\": 1,\n"
           "  \"assetName\": <string>,\n"
           "  \"segments\": <int>,\n"
           "  \"radius\": <number>,\n"
           "  \"height\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateCylinder\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GenerateCylinderCommand::isReadOnly() const
{
    return false;
}

void GenerateCylinderCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    assetName = node["assetName"].asString();
    segments  = static_cast<size_t>(std::max(3, node["segments"].asInt()));
    radius    = static_cast<float>(node["radius"].asDouble());
    height    = static_cast<float>(node["height"].asDouble());
}

Polyglot::Node GenerateCylinderCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::cylinder(segments, height, radius));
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

bool GenerateCylinderCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GenerateCylinderCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GenerateCylinderCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GenerateCylinderCommand::getUndoSize() const
{
    return sizeof(GenerateCylinderCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
