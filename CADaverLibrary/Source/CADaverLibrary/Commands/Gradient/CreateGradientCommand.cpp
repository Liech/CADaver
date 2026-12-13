#include "Commands/Gradient/CreateGradientCommand.h"

#include "Database/Asset/GradientAsset.h"
#include "Database/Database.h"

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
           "  \"name\": <string> (optional),\n"
           "  \"interpolation\": \"Step\"|\"Linear\"|\"Smoothstep\"|\"Smootherstep\"|\"EaseIn\"|\"EaseOut\"|\"EaseInOut\"|\"MonotoneCubic\"|\"CatmullRom\"|<int> (optional),\n"
           "  \"stops\": [ {\"position\": <double>, \"value\": <double>}, ... ] (optional)\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateGradient\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

CADacomb::Interpolation::InterpolationCurve CreateGradientCommand::parseInterpolation(const Polyglot::Node& node)
{
    if (node.isString())
    {
        std::string value = node.asString();
        if (value == "Step")
        {
            return CADacomb::Interpolation::InterpolationCurve::Step;
        }
        if (value == "Linear")
        {
            return CADacomb::Interpolation::InterpolationCurve::Linear;
        }
        if (value == "Smoothstep")
        {
            return CADacomb::Interpolation::InterpolationCurve::Smoothstep;
        }
        if (value == "Smootherstep")
        {
            return CADacomb::Interpolation::InterpolationCurve::Smootherstep;
        }
        if (value == "EaseIn")
        {
            return CADacomb::Interpolation::InterpolationCurve::EaseIn;
        }
        if (value == "EaseOut")
        {
            return CADacomb::Interpolation::InterpolationCurve::EaseOut;
        }
        if (value == "EaseInOut")
        {
            return CADacomb::Interpolation::InterpolationCurve::EaseInOut;
        }
        if (value == "MonotoneCubic")
        {
            return CADacomb::Interpolation::InterpolationCurve::MonotoneCubic;
        }
        if (value == "CatmullRom")
        {
            return CADacomb::Interpolation::InterpolationCurve::CatmullRom;
        }
        return CADacomb::Interpolation::InterpolationCurve::Linear;
    }

    int idx = node.asInt();
    if (idx < 0 || idx > static_cast<int>(CADacomb::Interpolation::InterpolationCurve::CatmullRom))
    {
        return CADacomb::Interpolation::InterpolationCurve::Linear;
    }
    return static_cast<CADacomb::Interpolation::InterpolationCurve>(idx);
}

void CreateGradientCommand::setInput(const Polyglot::Node& input)
{
    name     = input.contains("name") ? input["name"].asString() : "Gradient";
    gradient = CADacomb::Interpolation::Gradient();

    if (input.contains("interpolation"))
    {
        gradient.setInterpolation(parseInterpolation(input["interpolation"]));
    }

    if (input.contains("stops") && input["stops"].isArray())
    {
        for (const Polyglot::Node& entry : input["stops"].asArray())
        {
            gradient.addStop(entry["position"].asDouble(), entry["value"].asDouble());
        }
    }
    else
    {
        gradient.addStop(0.0, 0.0);
        gradient.addStop(1.0, 1.0);
    }
}

Polyglot::Node CreateGradientCommand::execute(Database& database)
{
    createdAsset = std::make_shared<GradientAsset>();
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
