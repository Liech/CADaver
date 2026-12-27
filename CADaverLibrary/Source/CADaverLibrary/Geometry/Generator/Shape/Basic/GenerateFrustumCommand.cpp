#include "Geometry/Generator/Shape/Basic/GenerateFrustumCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <algorithm>

GenerateFrustumCommand::GenerateFrustumCommand() {}

GenerateFrustumCommand::~GenerateFrustumCommand() {}

std::string GenerateFrustumCommand::getType() const
{
    return "GenerateFrustum";
}

int GenerateFrustumCommand::getVersion() const
{
    return 1;
}

std::string GenerateFrustumCommand::getDescription() const
{
    return "Command: GenerateFrustum\n"
           "Version: 1\n"
           "Purpose: Generates a parametric frustum triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateFrustum\",\n"
           "  \"version\": 1,\n"
           "  \"assetName\": <string>,\n"
           "  \"segments\": <int>,\n"
           "  \"bottomRadius\": <number>,\n"
           "  \"topRadius\": <number>,\n"
           "  \"height\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateFrustum\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GenerateFrustumCommand::isReadOnly() const
{
    return false;
}

void GenerateFrustumCommand::setInput(const Polyglot::Node& node)
{
    assetGuid    = CADacomb::GUID(node["assetGuid"].asString());
    assetName    = node["assetName"].asString();
    segments     = static_cast<size_t>(std::max(3, node["segments"].asInt()));
    bottomRadius = static_cast<float>(node["bottomRadius"].asDouble());
    topRadius    = static_cast<float>(node["topRadius"].asDouble());
    height       = static_cast<float>(node["height"].asDouble());
}

Polyglot::Node GenerateFrustumCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::frustum(segments, bottomRadius, topRadius, height));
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

bool GenerateFrustumCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GenerateFrustumCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GenerateFrustumCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GenerateFrustumCommand::getUndoSize() const
{
    return sizeof(GenerateFrustumCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
