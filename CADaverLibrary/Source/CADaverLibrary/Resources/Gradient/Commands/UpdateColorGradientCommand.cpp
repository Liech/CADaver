#include "Resources/Gradient/Commands/UpdateColorGradientCommand.h"

#include "Core/Database/Database.h"
#include "Resources/Gradient/ColorGradientAsset.h"
#include "Resources/Gradient/GradientAsset.h"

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
           "  \"interpolation\": \"Step\"|\"Linear\"|\"Smoothstep\"|\"Smootherstep\"|\"EaseIn\"|\"EaseOut\"|\"EaseInOut\"|\"MonotoneCubic\"|\"CatmullRom\",\n"
           "  \"colorSpace\": \"LinearRGB\"|\"SRGB\"|\"HSV\"|\"HSL\"|\"Oklab\"|\"Oklch\",\n"
           "  \"stops\": [ {\"position\": <double>, \"color\": [<float>, <float>, <float>, <float>]}, ... ]\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateColorGradient\",\n"
           "  \"version\": 1\n"
           "}";
}

bool UpdateColorGradientCommand::isReadOnly() const
{
    return false;
}

void UpdateColorGradientCommand::setInput(const Polyglot::Node& input)
{
    assetGuid        = CADacomb::GUID(input["assetGuid"].asString());
    newColorGradient = CADacomb::Interpolation::ColorGradient();
    newColorGradient.setInterpolation(GradientAsset::interpolationFromString(input["interpolation"].asString()));
    newColorGradient.setColorSpace(ColorGradientAsset::colorSpaceFromString(input["colorSpace"].asString()));

    for (const Polyglot::Node& entry : input["stops"].asArray())
    {
        newColorGradient.addStop(entry["position"].asDouble(), CADacomb::Interpolation::Color::fromJson(entry["color"].toJson()));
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
      {     "assetGuid",                                                                                                   asset->getId().toString()                        },
      { "interpolation",                                                                                                                                        "Smoothstep" },
      {    "colorSpace",                                                                                                                                               "HSV" },
      {         "stops",
       std::vector<Polyglot::Node>{ Polyglot::Node({ { "position", 0.0 }, { "color", Polyglot::Node(CADacomb::Interpolation::Color(1.0f, 0.0f, 0.0f, 1.0f).toJson()) } }),
       Polyglot::Node({ { "position", 1.0 }, { "color", Polyglot::Node(CADacomb::Interpolation::Color(0.0f, 1.0f, 0.0f, 1.0f).toJson()) } }) }                              }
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
