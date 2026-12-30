#include "Geometry/Generator/GenerateFunctionSdfCommand.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Math/Formula/FormulaLuaEvaluator.h"
#include "Core/Database/Database.h"
#include "Geometry/Sdf/SdfResource.h"
#include "Region/BoxRegionAsset.h"
#include <stdexcept>

GenerateFunctionSdfCommand::GenerateFunctionSdfCommand() {}

GenerateFunctionSdfCommand::~GenerateFunctionSdfCommand() {}

std::string GenerateFunctionSdfCommand::getType() const
{
    return "GenerateFunctionSdf";
}

int GenerateFunctionSdfCommand::getVersion() const
{
    return 1;
}

std::string GenerateFunctionSdfCommand::getDescription() const
{
    return "Command: GenerateFunctionSdf\n"
           "Version: 1\n"
           "Purpose: Generates a BoxRegionAsset with a linked SdfResource from a Slang-dialect Formula mapping input[0..2] to signed distance output[0] (< 0 inside).\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateFunctionSdf\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"assetName\": <string>,\n"
           "  \"formula\": <Formula JSON object>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GenerateFunctionSdf\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

void GenerateFunctionSdfCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    assetName = node["assetName"].asString();
    formula   = CADacomb::Formula::fromJson(node["formula"].toJson());
}

void GenerateFunctionSdfCommand::execute(Database& database)
{
    CADacomb::FormulaLuaEvaluator evaluator;
    std::string                   error;
    if (!evaluator.compile(formula, error))
    {
        throw std::runtime_error(std::string("GenerationFailed") + ": " + (error.empty() ? "Failed to compile SDF formula" : error));
    }

    try
    {
        glm::dvec3         center = (bounds.getMin() + bounds.getMax()) * 0.5;
        std::vector<float> sample = evaluator.evaluate({ static_cast<float>(center.x), static_cast<float>(center.y), static_cast<float>(center.z) });
        if (sample.empty())
        {
            throw std::runtime_error(std::string("GenerationFailed") + ": " + ("SDF formula produced no output value"));
        }
    }
    catch (const std::exception& e)
    {
        throw std::runtime_error(std::string("GenerationFailed") + ": " + (std::string("SDF formula evaluation failed: ") + e.what()));
    }

    auto boxRegion = std::make_shared<BoxRegionAsset>();
    boxRegion->setId(assetGuid);
    boxRegion->setName(assetName);
    boxRegion->setBounds(bounds);

    auto sdfResource = std::make_shared<SdfResource>();
    sdfResource->setName(assetName);
    sdfResource->setFormula(formula);

    Project& project = database.getProject();
    project.addAsset(boxRegion);
    project.addAsset(sdfResource);
    project.linkResource(boxRegion->getId(), sdfResource->getId(), "Volume");

    createdRegion   = boxRegion;
    createdResource = sdfResource;

    return;
}

bool GenerateFunctionSdfCommand::isUndoable() const
{
    return createdRegion != nullptr && createdResource != nullptr;
}

void GenerateFunctionSdfCommand::undo(Database& database)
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

void GenerateFunctionSdfCommand::redo(Database& database)
{
    if (createdRegion && createdResource)
    {
        Project& project = database.getProject();
        project.addAsset(createdRegion);
        project.addAsset(createdResource);
        project.linkResource(createdRegion->getId(), createdResource->getId(), "Volume");
    }
}

size_t GenerateFunctionSdfCommand::getUndoSize() const
{
    return sizeof(GenerateFunctionSdfCommand) + (createdRegion ? createdRegion->getSizeInBytes() : 0) + (createdResource ? createdResource->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("GenerateFunctionSdfCommand/TypeAndVersion")
{
    GenerateFunctionSdfCommand cmd;
    CHECK(cmd.getType() == "GenerateFunctionSdf");
    CHECK(cmd.getVersion() == 1);
    CHECK_FALSE(cmd.getDescription().empty());
}

TEST_CASE("GenerateFunctionSdfCommand/ExecuteFormulaAndUndoRedo")
{
    CADacomb::Formula formula;
    formula.setName("sphereSdf");
    formula.setInputCount(3);
    formula.setOutputCount(1);
    formula.setExpression("float3 p = float3(input[0], input[1], input[2]);\noutput[0] = length(p) - 0.5;");

    Database                   database;
    CADacomb::GUID             guid = CADacomb::GUID::random();
    GenerateFunctionSdfCommand cmd;
    cmd.setInput({
      {      "type",            "GenerateFunctionSdf" },
      {   "version",                                1 },
      { "assetGuid",                  guid.toString() },
      { "assetName",                     "FormulaSdf" },
      {   "formula", Polyglot::Node(formula.toJson()) }
    });
    REQUIRE_NOTHROW(cmd.execute(database));
    REQUIRE(database.getProject().hasAsset(guid));
    CHECK(database.getProject().getAsset(guid)->getType() == "BoxRegion");
    auto linkedSdf = database.getProject().getLinkedAsset(guid, "Volume");
    REQUIRE(linkedSdf != nullptr);
    CHECK(linkedSdf->getType() == "Sdf");
    CHECK(cmd.isUndoable());

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(guid));
    CHECK_FALSE(database.getProject().hasAsset(linkedSdf->getId()));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(guid));
    CHECK(database.getProject().getLinkedAsset(guid, "Volume") != nullptr);
}
#endif
