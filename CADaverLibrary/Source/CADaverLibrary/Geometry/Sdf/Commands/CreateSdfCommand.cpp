#include "Geometry/Sdf/Commands/CreateSdfCommand.h"

#include "CADacomb/Math/Formula/FormulaLuaEvaluator.h"
#include "Core/Database/Database.h"
#include "Geometry/Sdf/SdfResource.h"

#include <stdexcept>

CreateSdfCommand::CreateSdfCommand() {}

CreateSdfCommand::~CreateSdfCommand() {}

std::string CreateSdfCommand::getType() const
{
    return "CreateSdf";
}

int CreateSdfCommand::getVersion() const
{
    return 1;
}

std::string CreateSdfCommand::getDescription() const
{
    return "Command: CreateSdf\n"
           "Version: 1\n"
           "Purpose: Creates a link-only SdfResource (without a BoxRegionAsset) for CSG composition or linking into an existing region.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateSdf\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"assetName\": <string>,\n"
           "  \"formula\": <Formula JSON object>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateSdf\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

void CreateSdfCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    assetName = node["assetName"].asString();
    formula   = CADacomb::Formula::fromJson(node["formula"].toJson());
}

void CreateSdfCommand::execute(Database& database)
{
    CADacomb::FormulaLuaEvaluator evaluator;
    std::string                   error;
    if (!evaluator.compile(formula, error))
    {
        throw std::runtime_error(std::string("GenerationFailed") + ": " + (error.empty() ? "Failed to compile SDF formula" : error));
    }

    auto resource = std::make_shared<SdfResource>();
    resource->setId(assetGuid);
    resource->setName(assetName);
    resource->setFormula(formula);

    database.getProject().addAsset(resource);
    createdResource = resource;
}

bool CreateSdfCommand::isUndoable() const
{
    return createdResource != nullptr;
}

void CreateSdfCommand::undo(Database& database)
{
    if (createdResource)
    {
        database.getProject().removeAsset(createdResource->getId());
    }
}

void CreateSdfCommand::redo(Database& database)
{
    if (createdResource)
    {
        database.getProject().addAsset(createdResource);
    }
}

size_t CreateSdfCommand::getUndoSize() const
{
    return sizeof(CreateSdfCommand) + (createdResource ? createdResource->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateSdfCommand/ExecuteAndUndoRedo")
{
    CADacomb::Formula formula;
    formula.setName("childSphere");
    formula.setInputCount(3);
    formula.setOutputCount(1);
    formula.setExpression("output[0] = length(float3(input[0], input[1], input[2])) - 0.5;");

    Database         database;
    CADacomb::GUID   guid = CADacomb::GUID::random();
    CreateSdfCommand cmd;
    cmd.setInput({
      {      "type",                      "CreateSdf" },
      {   "version",                                1 },
      { "assetGuid",                  guid.toString() },
      { "assetName",                       "ChildSdf" },
      {   "formula", Polyglot::Node(formula.toJson()) }
    });
    REQUIRE_NOTHROW(cmd.execute(database));
    REQUIRE(database.getProject().hasAsset(guid));
    CHECK(database.getProject().getAsset(guid)->getType() == "Sdf");

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(guid));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(guid));
}
#endif
