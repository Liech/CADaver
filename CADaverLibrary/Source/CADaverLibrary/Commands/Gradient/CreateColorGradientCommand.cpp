#include "Commands/Gradient/CreateColorGradientCommand.h"

#include "Database/Asset/ColorGradientAsset.h"
#include "Database/Database.h"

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
           "  \"name\": <string> (optional),\n"
           "  \"interpolation\": \"Step\"|\"Linear\"|\"Smoothstep\"|\"Smootherstep\"|\"EaseIn\"|\"EaseOut\"|\"EaseInOut\"|\"MonotoneCubic\"|\"CatmullRom\"|<int> (optional),\n"
           "  \"colorSpace\": \"LinearRGB\"|\"SRGB\"|\"HSV\"|\"HSL\"|\"Oklab\"|\"Oklch\"|<int> (optional),\n"
           "  \"stops\": [ {\"position\": <double>, \"color\": \"#RRGGBB\" | {\"r\": <float>, \"g\": <float>, \"b\": <float>, \"a\": <float>}}, ... ] (optional)\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateColorGradient\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

CADacomb::Interpolation::InterpolationCurve CreateColorGradientCommand::parseInterpolation(const Polyglot::Node& node)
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

CADacomb::Interpolation::ColorInterpolation CreateColorGradientCommand::parseColorSpace(const Polyglot::Node& node)
{
    if (node.isString())
    {
        std::string value = node.asString();
        if (value == "LinearRGB")
        {
            return CADacomb::Interpolation::ColorInterpolation::LinearRGB;
        }
        if (value == "SRGB" || value == "sRGB")
        {
            return CADacomb::Interpolation::ColorInterpolation::SRGB;
        }
        if (value == "HSV")
        {
            return CADacomb::Interpolation::ColorInterpolation::HSV;
        }
        if (value == "HSL")
        {
            return CADacomb::Interpolation::ColorInterpolation::HSL;
        }
        if (value == "Oklab")
        {
            return CADacomb::Interpolation::ColorInterpolation::Oklab;
        }
        if (value == "Oklch")
        {
            return CADacomb::Interpolation::ColorInterpolation::Oklch;
        }
        return CADacomb::Interpolation::ColorInterpolation::Oklab;
    }

    int idx = node.asInt();
    if (idx < 0 || idx > static_cast<int>(CADacomb::Interpolation::ColorInterpolation::Oklch))
    {
        return CADacomb::Interpolation::ColorInterpolation::Oklab;
    }
    return static_cast<CADacomb::Interpolation::ColorInterpolation>(idx);
}

CADacomb::Interpolation::Color CreateColorGradientCommand::parseColor(const Polyglot::Node& node)
{
    if (node.isString())
    {
        return CADacomb::Interpolation::Color::fromHex(node.asString());
    }
    return CADacomb::Interpolation::Color::fromJson(node.toJson());
}

void CreateColorGradientCommand::setInput(const Polyglot::Node& input)
{
    name          = input.contains("name") ? input["name"].asString() : "ColorGradient";
    colorGradient = CADacomb::Interpolation::ColorGradient();

    if (input.contains("interpolation"))
    {
        colorGradient.setInterpolation(parseInterpolation(input["interpolation"]));
    }

    if (input.contains("colorSpace"))
    {
        colorGradient.setColorSpace(parseColorSpace(input["colorSpace"]));
    }

    if (input.contains("stops") && input["stops"].isArray())
    {
        for (const Polyglot::Node& entry : input["stops"].asArray())
        {
            colorGradient.addStop(entry["position"].asDouble(), parseColor(entry["color"]));
        }
    }
    else
    {
        colorGradient.addStop(0.0, CADacomb::Interpolation::Color::fromHex("#1E3A8A"));
        colorGradient.addStop(0.5, CADacomb::Interpolation::Color::fromHex("#10B981"));
        colorGradient.addStop(1.0, CADacomb::Interpolation::Color::fromHex("#F59E0B"));
    }
}

Polyglot::Node CreateColorGradientCommand::execute(Database& database)
{
    createdAsset = std::make_shared<ColorGradientAsset>();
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
      {          "name",                                                                                                                                                       "HeatMap" },
      { "interpolation",                                                                                                                                                        "Linear" },
      {    "colorSpace",                                                                                                                                                         "Oklch" },
      {         "stops", std::vector<Polyglot::Node>{ Polyglot::Node({ { "position", 0.0 }, { "color", "#0000FF" } }), Polyglot::Node({ { "position", 1.0 }, { "color", "#FF0000" } }) } }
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
