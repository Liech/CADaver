#include "Resources/Gradient/Commands/CreateColorGradientCommand.h"

#include "Core/Database/Database.h"
#include "Resources/Gradient/ColorGradientAsset.h"
#include "Resources/Gradient/GradientAsset.h"

CreateColorGradientCommand::CreateColorGradientCommand() {}

CreateColorGradientCommand::~CreateColorGradientCommand() {}

std::string CreateColorGradientCommand::getType() const
{
    return "CreateColorGradient";
}

int CreateColorGradientCommand::getVersion() const
{
    return 1;
}

std::string CreateColorGradientCommand::getDescription() const
{
    return "Command: CreateColorGradient\n"
           "Version: 1\n"
           "Purpose: Creates a new ColorGradientAsset in the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateColorGradient\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"interpolation\": \"Step\"|\"Linear\"|\"Smoothstep\"|\"Smootherstep\"|\"EaseIn\"|\"EaseOut\"|\"EaseInOut\"|\"MonotoneCubic\"|\"CatmullRom\",\n"
           "  \"colorSpace\": \"LinearRGB\"|\"SRGB\"|\"HSV\"|\"HSL\"|\"Oklab\"|\"Oklch\",\n"
           "  \"stops\": [ {\"position\": <double>, \"color\": [<float>, <float>, <float>, <float>]}, ... ]\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateColorGradient\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateColorGradientCommand::isReadOnly() const
{
    return false;
}

void CreateColorGradientCommand::setInput(const Polyglot::Node& input)
{
    assetGuid     = CADacomb::GUID(input["assetGuid"].asString());
    name          = input["name"].asString();
    colorGradient = CADacomb::Interpolation::ColorGradient();
    colorGradient.setInterpolation(GradientAsset::interpolationFromString(input["interpolation"].asString()));
    colorGradient.setColorSpace(ColorGradientAsset::colorSpaceFromString(input["colorSpace"].asString()));

    for (const Polyglot::Node& entry : input["stops"].asArray())
    {
        colorGradient.addStop(entry["position"].asDouble(), CADacomb::Interpolation::Color::fromJson(entry["color"].toJson()));
    }
}

Polyglot::Node CreateColorGradientCommand::execute(Database& database)
{
    createdAsset = std::make_shared<ColorGradientAsset>();
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    createdAsset->setColorGradient(colorGradient);
    database.getProject().addAsset(createdAsset);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateColorGradientCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateColorGradientCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateColorGradientCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t CreateColorGradientCommand::getUndoSize() const
{
    return sizeof(CreateColorGradientCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateColorGradientCommand/CreatesAndSupportsUndoRedo")
{
    Database                   database;
    CreateColorGradientCommand cmd;
    cmd.setInput(Polyglot::Node({
      {     "assetGuid",                                                                                         CADacomb::GUID::random().toString()                        },
      {          "name",                                                                                                                                           "HeatMap" },
      { "interpolation",                                                                                                                                            "Linear" },
      {    "colorSpace",                                                                                                                                             "Oklch" },
      {         "stops",
       std::vector<Polyglot::Node>{ Polyglot::Node({ { "position", 0.0 }, { "color", Polyglot::Node(CADacomb::Interpolation::Color(0.0f, 0.0f, 1.0f, 1.0f).toJson()) } }),
       Polyglot::Node({ { "position", 1.0 }, { "color", Polyglot::Node(CADacomb::Interpolation::Color(1.0f, 0.0f, 0.0f, 1.0f).toJson()) } }) }                              }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "CreateColorGradient");
    CADacomb::GUID assetId(res.at("asset").get<std::string>());
    REQUIRE(database.getProject().hasAsset(assetId));

    auto gradAsset = std::dynamic_pointer_cast<ColorGradientAsset>(database.getProject().getAsset(assetId));
    REQUIRE(gradAsset != nullptr);
    CHECK(gradAsset->getName() == "HeatMap");
    CHECK(gradAsset->getColorGradient().getColorSpace() == CADacomb::Interpolation::ColorInterpolation::Oklch);
    REQUIRE(gradAsset->getColorGradient().getStops().size() == 2);

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(assetId));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(assetId));
}
#endif
