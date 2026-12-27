#include "Geometry/Generator/Shape/Complex/GeneratePlateWithHolesCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <algorithm>

GeneratePlateWithHolesCommand::GeneratePlateWithHolesCommand() {}

GeneratePlateWithHolesCommand::~GeneratePlateWithHolesCommand() {}

std::string GeneratePlateWithHolesCommand::getType() const
{
    return "GeneratePlateWithHoles";
}

int GeneratePlateWithHolesCommand::getVersion() const
{
    return 1;
}

std::string GeneratePlateWithHolesCommand::getDescription() const
{
    return "Command: GeneratePlateWithHoles\n"
           "Version: 1\n"
           "Purpose: Generates a parametric plate with holes triangulation asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GeneratePlateWithHoles\",\n"
           "  \"version\": 1,\n"
           "  \"assetName\": <string>,\n"
           "  \"segments\": <int>,\n"
           "  \"length\": <number>,\n"
           "  \"width\": <number>,\n"
           "  \"thickness\": <number>,\n"
           "  \"holeRadius\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GeneratePlateWithHoles\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GeneratePlateWithHolesCommand::isReadOnly() const
{
    return false;
}

void GeneratePlateWithHolesCommand::setInput(const Polyglot::Node& node)
{
    assetGuid  = CADacomb::GUID(node["assetGuid"].asString());
    assetName  = node["assetName"].asString();
    segments   = static_cast<size_t>(std::max(3, node["segments"].asInt()));
    length     = static_cast<float>(node["length"].asDouble());
    width      = static_cast<float>(node["width"].asDouble());
    thickness  = static_cast<float>(node["thickness"].asDouble());
    holeRadius = static_cast<float>(node["holeRadius"].asDouble());
}

Polyglot::Node GeneratePlateWithHolesCommand::execute(Database& database)
{
    CADacomb::ProgressBar                    bar(2, "Generating " + getType());
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::plateWithHoles(segments, length, width, thickness, holeRadius));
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

bool GeneratePlateWithHolesCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void GeneratePlateWithHolesCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void GeneratePlateWithHolesCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t GeneratePlateWithHolesCommand::getUndoSize() const
{
    return sizeof(GeneratePlateWithHolesCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
