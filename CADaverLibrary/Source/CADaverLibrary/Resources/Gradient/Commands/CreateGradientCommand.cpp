#include "Resources/Gradient/Commands/CreateGradientCommand.h"

#include "Core/Database/Database.h"
#include "Resources/Gradient/GradientAsset.h"

CreateGradientCommand::CreateGradientCommand() {}

CreateGradientCommand::~CreateGradientCommand() {}

std::string CreateGradientCommand::getType() const
{
    return "CreateGradient";
}

int CreateGradientCommand::getVersion() const
{
    return 1;
}

std::string CreateGradientCommand::getDescription() const
{
    return "Command: CreateGradient\n"
           "Version: 1\n"
           "Purpose: Creates a new GradientAsset in the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateGradient\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"interpolation\": \"Step\"|\"Linear\"|\"Smoothstep\"|\"Smootherstep\"|\"EaseIn\"|\"EaseOut\"|\"EaseInOut\"|\"MonotoneCubic\"|\"CatmullRom\",\n"
           "  \"stops\": [ {\"position\": <double>, \"value\": <double>}, ... ]\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateGradient\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateGradientCommand::isReadOnly() const
{
    return false;
}

void CreateGradientCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
    name      = input["name"].asString();
    gradient  = CADacomb::Interpolation::Gradient();
    gradient.setInterpolation(GradientAsset::interpolationFromString(input["interpolation"].asString()));

    for (const Polyglot::Node& entry : input["stops"].asArray())
    {
        gradient.addStop(entry["position"].asDouble(), entry["value"].asDouble());
    }
}

Polyglot::Node CreateGradientCommand::execute(Database& database)
{
    createdAsset = std::make_shared<GradientAsset>();
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    createdAsset->setGradient(gradient);
    database.getProject().addAsset(createdAsset);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateGradientCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateGradientCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateGradientCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t CreateGradientCommand::getUndoSize() const
{
    return sizeof(CreateGradientCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateGradientCommand/CreatesAndSupportsUndoRedo")
{
    Database              database;
    CreateGradientCommand cmd;
    cmd.setInput(Polyglot::Node({
      {     "assetGuid",                                                                                                                 CADacomb::GUID::random().toString() },
      {          "name",                                                                                                                                       "SpineLength" },
      { "interpolation",                                                                                                                                        "Smoothstep" },
      {         "stops", std::vector<Polyglot::Node>{ Polyglot::Node({ { "position", 0.0 }, { "value", 0.2 } }), Polyglot::Node({ { "position", 1.0 }, { "value", 0.8 } }) } }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "CreateGradient");
    CADacomb::GUID assetId(res.at("asset").get<std::string>());
    REQUIRE(database.getProject().hasAsset(assetId));

    auto gradAsset = std::dynamic_pointer_cast<GradientAsset>(database.getProject().getAsset(assetId));
    REQUIRE(gradAsset != nullptr);
    CHECK(gradAsset->getName() == "SpineLength");
    CHECK(gradAsset->getGradient().getInterpolation() == CADacomb::Interpolation::InterpolationCurve::Smoothstep);
    REQUIRE(gradAsset->getGradient().getStops().size() == 2);
    CHECK(gradAsset->getGradient().evaluate(0.5) == Catch::Approx(0.5));

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(assetId));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(assetId));
}
#endif
