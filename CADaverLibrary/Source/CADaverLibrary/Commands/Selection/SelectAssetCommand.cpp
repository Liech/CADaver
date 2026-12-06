#include "Commands/Selection/SelectAssetCommand.h"

#include "Database/Database.h"
#include "Database/Selection/SelectionEntry.h"
#include "Database/Selection/SubObjectSelection.h"
#include "Database/Selection/SubObjectSelectionFactory.h"

SelectAssetCommand::SelectAssetCommand() {}

SelectAssetCommand::~SelectAssetCommand() {}

std::string SelectAssetCommand::getType() const
{
    return "SelectAsset";
}

int SelectAssetCommand::getVersion() const
{
    return 1;
}

std::string SelectAssetCommand::getDescription() const
{
    return "Command: SelectAsset\n"
           "Version: 1\n"
           "Purpose: Selects or deselects an asset or subasset in the database, optionally with subobject selection details.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SelectAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"mode\": \"Replace\" | \"Add\" | \"Remove\",\n"
           "  \"subObjects\": <object|null>\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SelectAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

void SelectAssetCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    mode      = node["mode"].asString();
    if (node.contains("subObjects"))
    {
        subObjectsJson = node["subObjects"].toJson();
    }
    else
    {
        subObjectsJson = nullptr;
    }
}

nlohmann::json SelectAssetCommand::execute(Database& database)
{
    if (!database.getProject().hasAsset(assetGuid))
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    if (mode != "Replace" && mode != "Add" && mode != "Remove")
    {
        return createErrorResponse("InvalidMode", "Invalid selection mode: " + mode);
    }

    SelectionEntry entry;
    entry.setTargetGuid(assetGuid);
    if (subObjectsJson.is_array())
    {
        for (const auto& item : subObjectsJson)
        {
            entry.addSubObject(SubObjectSelectionFactory::fromJson(item));
        }
    }
    else if (subObjectsJson.is_object())
    {
        entry.addSubObject(SubObjectSelectionFactory::fromJson(subObjectsJson));
    }

    if (mode == "Remove")
    {
        database.getSelection().removeSelection(entry);
    }
    else if (mode == "Add")
    {
        database.getSelection().addSelection(entry);
    }
    else
    {
        database.getSelection().select(entry);
    }

    return createResponse({
      { "assetGuid", assetGuid.toString() }
    });
}

#ifdef ISTESTPROJECT
#include "Database/Asset/Geometry/TriangulationAsset.h"
#include "Polyglot/Node.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("SelectAssetCommand/ReplaceAddRemoveAndInvalidMode")
{
    Database database;
    auto     assetA = std::make_shared<TriangulationAsset>();
    auto     assetB = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(assetA);
    database.getProject().addAsset(assetB);

    SelectAssetCommand cmd;
    cmd.setInput(Polyglot::Node({
      {  "assetGuid", assetA->getId().toString() },
      {       "mode",                  "Replace" },
      { "subObjects",                    nullptr }
    }));
    CHECK(cmd.execute(database).at("type").get<std::string>() == "SelectAsset");
    CHECK(database.getSelection().isSelected(assetA->getId()));

    cmd.setInput(Polyglot::Node({
      {  "assetGuid", assetB->getId().toString() },
      {       "mode",                      "Add" },
      { "subObjects",                    nullptr }
    }));
    CHECK(cmd.execute(database).at("type").get<std::string>() == "SelectAsset");
    CHECK(database.getSelection().isSelected(assetA->getId()));
    CHECK(database.getSelection().isSelected(assetB->getId()));

    cmd.setInput(Polyglot::Node({
      {  "assetGuid", assetA->getId().toString() },
      {       "mode",                   "Remove" },
      { "subObjects",                    nullptr }
    }));
    CHECK(cmd.execute(database).at("type").get<std::string>() == "SelectAsset");
    CHECK(!database.getSelection().isSelected(assetA->getId()));
    CHECK(database.getSelection().isSelected(assetB->getId()));

    cmd.setInput(Polyglot::Node({
      {  "assetGuid", assetB->getId().toString() },
      {       "mode",                  "Unknown" },
      { "subObjects",                    nullptr }
    }));
    nlohmann::json invalidRes = cmd.execute(database);
    CHECK(invalidRes.at("type").get<std::string>() == "Error");
    CHECK(invalidRes.at("command").get<std::string>() == "SelectAsset");
    CHECK(invalidRes.at("errorType").get<std::string>() == "InvalidMode");
}

TEST_CASE("SelectAssetCommand/SubObjectAddAndRemove")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);

    SelectAssetCommand cmd;
    cmd.setInput(Polyglot::Node({
      {  "assetGuid",                                          asset->getId().toString() },
      {       "mode",                                                          "Replace" },
      { "subObjects", { { "Version", 1 }, { "type", "Triangle" }, { "indices", { 4 } } } }
    }));
    CHECK(cmd.execute(database).at("type").get<std::string>() == "SelectAsset");

    cmd.setInput(Polyglot::Node({
      {  "assetGuid",                                          asset->getId().toString() },
      {       "mode",                                                              "Add" },
      { "subObjects", { { "Version", 1 }, { "type", "Triangle" }, { "indices", { 7 } } } }
    }));
    CHECK(cmd.execute(database).at("type").get<std::string>() == "SelectAsset");
    REQUIRE(database.getSelection().getEntries().size() == 1);
    CHECK(database.getSelection().getEntries()[0].toJson().at("subObjects").at(0).at("indices").size() == 2);

    cmd.setInput(Polyglot::Node({
      {  "assetGuid",                                          asset->getId().toString() },
      {       "mode",                                                           "Remove" },
      { "subObjects", { { "Version", 1 }, { "type", "Triangle" }, { "indices", { 4 } } } }
    }));
    CHECK(cmd.execute(database).at("type").get<std::string>() == "SelectAsset");
    REQUIRE(database.getSelection().isSelected(asset->getId()));
    CHECK(database.getSelection().getEntries()[0].toJson().at("subObjects").at(0).at("indices").size() == 1);

    cmd.setInput(Polyglot::Node({
      {  "assetGuid",                                          asset->getId().toString() },
      {       "mode",                                                           "Remove" },
      { "subObjects", { { "Version", 1 }, { "type", "Triangle" }, { "indices", { 7 } } } }
    }));
    CHECK(cmd.execute(database).at("type").get<std::string>() == "SelectAsset");
    CHECK(!database.getSelection().isSelected(asset->getId()));
}
#endif
