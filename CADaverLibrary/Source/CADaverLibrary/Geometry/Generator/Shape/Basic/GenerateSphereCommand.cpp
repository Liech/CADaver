#include "Geometry/Generator/Shape/Basic/GenerateSphereCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <algorithm>

GenerateSphereCommand::GenerateSphereCommand() {}

GenerateSphereCommand::~GenerateSphereCommand() {}

std::string GenerateSphereCommand::getType() const
{
    return "GenerateSphere";
}

int GenerateSphereCommand::getVersion() const
{
    return 1;
}

std::string GenerateSphereCommand::getDescription() const
{
    return "Command: GenerateSphere\n"
           "Version: 1\n"
           "Purpose: Generates a parametric sphere triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateSphere\",\n"
           "  \"version\": 1,\n"
           "  \"assetName\": <string>,\n"
           "  \"segments\": <int>,\n"
           "  \"rings\": <int>,\n"
           "  \"radius\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateSphere\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GenerateSphereCommand::isReadOnly() const
{
    return false;
}

void GenerateSphereCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    assetName = node["assetName"].asString();
    segments  = static_cast<size_t>(std::max(3, node["segments"].asInt()));
    rings     = static_cast<size_t>(std::max(2, node["rings"].asInt()));
    radius    = static_cast<float>(node["radius"].asDouble());
}

Polyglot::Node GenerateSphereCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::sphere(segments, rings, radius));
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

bool GenerateSphereCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GenerateSphereCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GenerateSphereCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GenerateSphereCommand::getUndoSize() const
{
    return sizeof(GenerateSphereCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
