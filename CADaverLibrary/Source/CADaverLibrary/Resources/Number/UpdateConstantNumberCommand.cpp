#include "Resources/Number/UpdateConstantNumberCommand.h"

#include "Core/Database/Database.h"
#include "Resources/Number/ConstantNumberAsset.h"

UpdateConstantNumberCommand::UpdateConstantNumberCommand() {}

UpdateConstantNumberCommand::~UpdateConstantNumberCommand() {}

std::string UpdateConstantNumberCommand::getType() const
{
    return "UpdateConstantNumber";
}

int UpdateConstantNumberCommand::getVersion() const
{
    return 1;
}

std::string UpdateConstantNumberCommand::getDescription() const
{
    return "Command: UpdateConstantNumber\n"
           "Version: 1\n"
           "Purpose: Updates the scalar value of a ConstantNumberAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateConstantNumber\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"value\": <double>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateConstantNumber\",\n"
           "  \"version\": 1\n"
           "}";
}

bool UpdateConstantNumberCommand::isReadOnly() const
{
    return false;
}

void UpdateConstantNumberCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
    newValue  = input["value"].asDouble();
}

Polyglot::Node UpdateConstantNumberCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto numberAsset = std::dynamic_pointer_cast<ConstantNumberAsset>(found);
    if (!numberAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a ConstantNumberAsset: " + assetGuid.toString());
    }

    previousValue = numberAsset->getValue();
    numberAsset->setValue(newValue);
    executed = true;

    return createResponse();
}

bool UpdateConstantNumberCommand::isUndoable() const
{
    return executed;
}

void UpdateConstantNumberCommand::undo(Database& database)
{
    auto numberAsset = std::dynamic_pointer_cast<ConstantNumberAsset>(database.getProject().getAsset(assetGuid));
    if (numberAsset)
    {
        numberAsset->setValue(previousValue);
    }
}

void UpdateConstantNumberCommand::redo(Database& database)
{
    auto numberAsset = std::dynamic_pointer_cast<ConstantNumberAsset>(database.getProject().getAsset(assetGuid));
    if (numberAsset)
    {
        numberAsset->setValue(newValue);
    }
}

size_t UpdateConstantNumberCommand::getUndoSize() const
{
    return sizeof(UpdateConstantNumberCommand);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("UpdateConstantNumberCommand/UpdatesAndSupportsUndoRedo")
{
    Database database;
    auto     asset = std::make_shared<ConstantNumberAsset>();
    asset->setName("thickness");
    asset->setValue(0.5);
    database.getProject().addAsset(asset);

    UpdateConstantNumberCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", asset->getId().toString() },
      {     "value",                       2.0 }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "UpdateConstantNumber");
    CHECK(asset->getValue() == Catch::Approx(2.0));

    cmd.undo(database);
    CHECK(asset->getValue() == Catch::Approx(0.5));

    cmd.redo(database);
    CHECK(asset->getValue() == Catch::Approx(2.0));
}
#endif
