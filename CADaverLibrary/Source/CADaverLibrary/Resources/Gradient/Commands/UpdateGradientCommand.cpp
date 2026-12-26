#include "Resources/Gradient/Commands/UpdateGradientCommand.h"

#include "Core/Database/Database.h"
#include "Resources/Gradient/GradientAsset.h"

UpdateGradientCommand::UpdateGradientCommand() {}

UpdateGradientCommand::~UpdateGradientCommand() {}

std::string UpdateGradientCommand::getType() const
{
    return "UpdateGradient";
}

int UpdateGradientCommand::getVersion() const
{
    return 1;
}

std::string UpdateGradientCommand::getDescription() const
{
    return "Command: UpdateGradient\n"
           "Version: 1\n"
           "Purpose: Updates the interpolation curve and stops of a GradientAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateGradient\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"interpolation\": \"Step\"|\"Linear\"|\"Smoothstep\"|\"Smootherstep\"|\"EaseIn\"|\"EaseOut\"|\"EaseInOut\"|\"MonotoneCubic\"|\"CatmullRom\",\n"
           "  \"stops\": [ {\"position\": <double>, \"value\": <double>}, ... ]\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateGradient\",\n"
           "  \"version\": 1\n"
           "}";
}

bool UpdateGradientCommand::isReadOnly() const
{
    return false;
}

void UpdateGradientCommand::setInput(const Polyglot::Node& input)
{
    assetGuid   = CADacomb::GUID(input["assetGuid"].asString());
    newGradient = CADacomb::Interpolation::Gradient();
    newGradient.setInterpolation(GradientAsset::interpolationFromString(input["interpolation"].asString()));

    for (const Polyglot::Node& entry : input["stops"].asArray())
    {
        newGradient.addStop(entry["position"].asDouble(), entry["value"].asDouble());
    }
}

Polyglot::Node UpdateGradientCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto gradientAsset = std::dynamic_pointer_cast<GradientAsset>(found);
    if (!gradientAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a GradientAsset: " + assetGuid.toString());
    }

    previousGradient = gradientAsset->getGradient();
    gradientAsset->setGradient(newGradient);
    executed = true;

    return createResponse();
}

bool UpdateGradientCommand::isUndoable() const
{
    return executed;
}

void UpdateGradientCommand::undo(Database& database)
{
    auto gradientAsset = std::dynamic_pointer_cast<GradientAsset>(database.getProject().getAsset(assetGuid));
    if (gradientAsset)
    {
        gradientAsset->setGradient(previousGradient);
    }
}

void UpdateGradientCommand::redo(Database& database)
{
    auto gradientAsset = std::dynamic_pointer_cast<GradientAsset>(database.getProject().getAsset(assetGuid));
    if (gradientAsset)
    {
        gradientAsset->setGradient(newGradient);
    }
}

size_t UpdateGradientCommand::getUndoSize() const
{
    size_t stopSize = sizeof(CADacomb::Interpolation::GradientStop<double>);
    return sizeof(UpdateGradientCommand) + (previousGradient.getStops().capacity() + newGradient.getStops().capacity()) * stopSize;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("UpdateGradientCommand/UpdatesAndSupportsUndoRedo")
{
    Database database;
    auto     asset = std::make_shared<GradientAsset>();
    asset->setName("Stiffness");
    CADacomb::Interpolation::Gradient initial;
    initial.addStop(0.0, 0.1);
    initial.addStop(1.0, 0.2);
    asset->setGradient(initial);
    database.getProject().addAsset(asset);

    UpdateGradientCommand cmd;
    cmd.setInput(Polyglot::Node({
      {     "assetGuid",                                                                                                                           asset->getId().toString() },
      { "interpolation",                                                                                                                                     "MonotoneCubic" },
      {         "stops", std::vector<Polyglot::Node>{ Polyglot::Node({ { "position", 0.0 }, { "value", 0.5 } }), Polyglot::Node({ { "position", 1.0 }, { "value", 1.0 } }) } }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "UpdateGradient");
    CHECK(asset->getGradient().getInterpolation() == CADacomb::Interpolation::InterpolationCurve::MonotoneCubic);
    CHECK(asset->getGradient().evaluate(0.0) == Catch::Approx(0.5));

    cmd.undo(database);
    CHECK(asset->getGradient().getInterpolation() == CADacomb::Interpolation::InterpolationCurve::Linear);
    CHECK(asset->getGradient().evaluate(0.0) == Catch::Approx(0.1));

    cmd.redo(database);
    CHECK(asset->getGradient().evaluate(0.0) == Catch::Approx(0.5));
}
#endif
