#include "Geometry/Generator/GenerateFunctionSvoCommand.h"

#include "CADacomb/Math/Formula/FormulaLuaEmitter.h"
#include "Core/Database/Database.h"
#include "Core/Utility/LuaSVOField.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Region/BoxRegionAsset.h"
#include <stdexcept>

GenerateFunctionSvoCommand::GenerateFunctionSvoCommand() {}

GenerateFunctionSvoCommand::~GenerateFunctionSvoCommand() {}

std::string GenerateFunctionSvoCommand::getType() const
{
    return "GenerateFunctionSvo";
}

int GenerateFunctionSvoCommand::getVersion() const
{
    return 1;
}

std::string GenerateFunctionSvoCommand::getDescription() const
{
    return "Command: GenerateFunctionSvo\n"
           "Version: 1\n"
           "Purpose: Generates a volumetric SVO asset by evaluating a Slang-dialect Formula mapping input[0..2] in [-1, 1]^3 to output[0] (< 0 inside).\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateFunctionSvo\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"assetName\": <string>,\n"
           "  \"dimension\": <uint>,\n"
           "  \"formula\": <Formula JSON object>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateFunctionSvo\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

void GenerateFunctionSvoCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    dimension = static_cast<uint32_t>(node["dimension"].asInt());
    assetName = node["assetName"].asString();
    formula   = CADacomb::Formula::fromJson(node["formula"].toJson());
}

void GenerateFunctionSvoCommand::execute(Database& database)
{
    std::string script = CADacomb::FormulaLuaEmitter::emit(formula);
    script += "\nfunction sdf(x, y, z)\n";
    script += "    return " + formula.getName() + "({ x, y, z })[1]\n";
    script += "end\n";

    std::string error;
    auto        svo = LuaSVOField::generateSVO(dimension, script, error);

    if (!svo)
    {
        throw std::runtime_error(std::string("GenerationFailed") + ": " + (error.empty() ? "Failed to generate function SVO" : error));
    }

    auto boxRegion = std::make_shared<BoxRegionAsset>();
    boxRegion->setId(assetGuid);
    boxRegion->setName(assetName);
    boxRegion->setBounds(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(static_cast<double>(dimension))));

    auto voxelResource = std::make_shared<Voxel1BitResource>();
    voxelResource->setName(assetName);
    voxelResource->setSVO(std::move(svo));

    Project& project = database.getProject();
    project.addAsset(boxRegion);
    project.addAsset(voxelResource);
    project.linkResource(boxRegion->getId(), voxelResource->getId(), "Volume");

    createdRegion   = boxRegion;
    createdResource = voxelResource;

    return;
}

bool GenerateFunctionSvoCommand::isUndoable() const
{
    return createdRegion != nullptr && createdResource != nullptr;
}

void GenerateFunctionSvoCommand::undo(Database& database)
{
    if (createdResource)
    {
        database.getProject().removeAsset(createdResource->getId());
    }
    if (createdRegion)
    {
        database.getProject().removeAsset(createdRegion->getId());
    }
}

void GenerateFunctionSvoCommand::redo(Database& database)
{
    if (createdRegion && createdResource)
    {
        Project& project = database.getProject();
        project.addAsset(createdRegion);
        project.addAsset(createdResource);
        project.linkResource(createdRegion->getId(), createdResource->getId(), "Volume");
    }
}

size_t GenerateFunctionSvoCommand::getUndoSize() const
{
    return sizeof(GenerateFunctionSvoCommand) + (createdRegion ? createdRegion->getSizeInBytes() : 0) + (createdResource ? createdResource->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("GenerateFunctionSvoCommand/TypeAndVersion")
{
    GenerateFunctionSvoCommand cmd;
    CHECK(cmd.getType() == "GenerateFunctionSvo");
    CHECK(cmd.getVersion() == 1);
    CHECK_FALSE(cmd.getDescription().empty());
}

TEST_CASE("GenerateFunctionSvoCommand/ExecuteFormulaAndUndoRedo")
{
    CADacomb::Formula formula;
    formula.setName("sphereSdf");
    formula.setInputCount(3);
    formula.setOutputCount(1);
    formula.setExpression("float3 p = float3(input[0], input[1], input[2]);\noutput[0] = length(p) - 0.5;");

    Database                   database;
    CADacomb::GUID             guid = CADacomb::GUID::random();
    GenerateFunctionSvoCommand cmd;
    cmd.setInput({
      {      "type",            "GenerateFunctionSvo" },
      {   "version",                                1 },
      { "assetGuid",                  guid.toString() },
      { "assetName",                  "FormulaSphere" },
      { "dimension",                               16 },
      {   "formula", Polyglot::Node(formula.toJson()) }
    });
    REQUIRE_NOTHROW(cmd.execute(database));
    REQUIRE(database.getProject().hasAsset(guid));
    CHECK(cmd.isUndoable());

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(guid));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(guid));
}
#endif
