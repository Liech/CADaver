#include "Commands/Gradient/UpdateColorGradientCommand.h"

#include "Database/Asset/ColorGradientAsset.h"
#include "Database/Database.h"

UpdateColorGradientCommand::UpdateColorGradientCommand() {}

UpdateColorGradientCommand::~UpdateColorGradientCommand() {}

std::string UpdateColorGradientCommand::getType() const
{
    return "UpdateColorGradient";
}

int UpdateColorGradientCommand::getVersion() const
{
    return 1;
}

std::string UpdateColorGradientCommand::getDescription() const
{
    return "Command: UpdateColorGradient\n"
           "Version: 1\n"
           "Purpose: Updates the interpolation curve, color space, and stops of a ColorGradientAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateColorGradient\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"interpolation\": \"Step\"|\"Linear\"|\"Smoothstep\"|\"Smootherstep\"|\"EaseIn\"|\"EaseOut\"|\"EaseInOut\"|\"MonotoneCubic\"|\"CatmullRom\"|<int>,\n"
           "  \"colorSpace\": \"LinearRGB\"|\"SRGB\"|\"HSV\"|\"HSL\"|\"Oklab\"|\"Oklch\"|<int>,\n"
           "  \"stops\": [ {\"position\": <double>, \"color\": \"#RRGGBB\" | {\"r\": <float>, \"g\": <float>, \"b\": <float>, \"a\": <float>}}, ... ]\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateColorGradient\",\n"
           "  \"version\": 1\n"
           "}";
}

CADacomb::Interpolation::InterpolationCurve UpdateColorGradientCommand::parseInterpolation(const Polyglot::Node& node)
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

CADacomb::Interpolation::ColorInterpolation UpdateColorGradientCommand::parseColorSpace(const Polyglot::Node& node)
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

CADacomb::Interpolation::Color UpdateColorGradientCommand::parseColor(const Polyglot::Node& node)
{
    if (node.isString())
    {
        return CADacomb::Interpolation::Color::fromHex(node.asString());
    }
    return CADacomb::Interpolation::Color::fromJson(node.toJson());
}

void UpdateColorGradientCommand::setInput(const Polyglot::Node& input)
{
    assetGuid        = CADacomb::GUID(input["assetGuid"].asString());
    newColorGradient = CADacomb::Interpolation::ColorGradient();

    if (input.contains("interpolation"))
    {
        newColorGradient.setInterpolation(parseInterpolation(input["interpolation"]));
    }

    if (input.contains("colorSpace"))
    {
        newColorGradient.setColorSpace(parseColorSpace(input["colorSpace"]));
    }

    if (input.contains("stops") && input["stops"].isArray())
    {
        for (const Polyglot::Node& entry : input["stops"].asArray())
        {
            newColorGradient.addStop(entry["position"].asDouble(), parseColor(entry["color"]));
        }
    }
}

Polyglot::Node UpdateColorGradientCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto colorGradientAsset = std::dynamic_pointer_cast<ColorGradientAsset>(found);
    if (!colorGradientAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a ColorGradientAsset: " + assetGuid.toString());
    }

    previousColorGradient = colorGradientAsset->getColorGradient();
    colorGradientAsset->setColorGradient(newColorGradient);
    executed = true;

    return createResponse();
}

bool UpdateColorGradientCommand::isUndoable() const
{
    return executed;
}

void UpdateColorGradientCommand::undo(Database& database)
{
    auto colorGradientAsset = std::dynamic_pointer_cast<ColorGradientAsset>(database.getProject().getAsset(assetGuid));
    if (colorGradientAsset)
    {
        colorGradientAsset->setColorGradient(previousColorGradient);
    }
}

void UpdateColorGradientCommand::redo(Database& database)
{
    auto colorGradientAsset = std::dynamic_pointer_cast<ColorGradientAsset>(database.getProject().getAsset(assetGuid));
    if (colorGradientAsset)
    {
        colorGradientAsset->setColorGradient(newColorGradient);
    }
}

size_t UpdateColorGradientCommand::getUndoSize() const
{
    size_t stopSize = sizeof(CADacomb::Interpolation::GradientStop<CADacomb::Interpolation::Color>);
    return sizeof(UpdateColorGradientCommand) + (previousColorGradient.getStops().capacity() + newColorGradient.getStops().capacity()) * stopSize;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("UpdateColorGradientCommand/UpdatesAndSupportsUndoRedo")
{
    Database database;
    auto     asset = std::make_shared<ColorGradientAsset>();
    asset->setName("SkinTint");
    CADacomb::Interpolation::ColorGradient initial;
    initial.addStop(0.0, CADacomb::Interpolation::Color::fromHex("#000000"));
    initial.addStop(1.0, CADacomb::Interpolation::Color::fromHex("#FFFFFF"));
    asset->setColorGradient(initial);
    database.getProject().addAsset(asset);

    UpdateColorGradientCommand cmd;
    cmd.setInput(Polyglot::Node({
      {     "assetGuid",                                                                                                                                       asset->getId().toString() },
      { "interpolation",                                                                                                                                                    "Smoothstep" },
      {    "colorSpace",                                                                                                                                                           "HSV" },
      {         "stops", std::vector<Polyglot::Node>{ Polyglot::Node({ { "position", 0.0 }, { "color", "#FF0000" } }), Polyglot::Node({ { "position", 1.0 }, { "color", "#00FF00" } }) } }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "UpdateColorGradient");
    CHECK(asset->getColorGradient().getColorSpace() == CADacomb::Interpolation::ColorInterpolation::HSV);
    CHECK(asset->getColorGradient().getInterpolation() == CADacomb::Interpolation::InterpolationCurve::Smoothstep);

    cmd.undo(database);
    CHECK(asset->getColorGradient().getColorSpace() == CADacomb::Interpolation::ColorInterpolation::Oklab);

    cmd.redo(database);
    CHECK(asset->getColorGradient().getColorSpace() == CADacomb::Interpolation::ColorInterpolation::HSV);
}
#endif
