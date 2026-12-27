#include "Resources/Material/CreateMaterialCommand.h"

#include "Core/Database/Database.h"
#include "Resources/Material/MaterialResource.h"

#include <algorithm>

CreateMaterialCommand::CreateMaterialCommand() {}

CreateMaterialCommand::~CreateMaterialCommand() {}

std::string CreateMaterialCommand::getType() const
{
    return "CreateMaterial";
}

int CreateMaterialCommand::getVersion() const
{
    return 1;
}

std::string CreateMaterialCommand::getDescription() const
{
    return "Command: CreateMaterial\n"
           "Version: 1\n"
           "Purpose: Creates a new MaterialResource in the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateMaterial\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"color\": [<float>, <float>, <float>],\n"
           "  \"index\": <int>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateMaterial\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateMaterialCommand::isReadOnly() const
{
    return false;
}

void CreateMaterialCommand::setInput(const Polyglot::Node& input)
{
    assetGuid                              = CADacomb::GUID(input["assetGuid"].asString());
    name                                   = input["name"].asString();
    const std::vector<Polyglot::Node>& col = input["color"].asArray();
    color                                  = glm::vec3(col[0].asFloat(), col[1].asFloat(), col[2].asFloat());
    int rawIndex                           = std::clamp(input["index"].asInt(), 0, 255);
    index                                  = static_cast<uint8_t>(rawIndex);
}

Polyglot::Node CreateMaterialCommand::execute(Database& database)
{
    createdAsset = std::make_shared<MaterialResource>();
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    createdAsset->setColor(color);
    createdAsset->setIndex(index);
    database.getProject().addAsset(createdAsset);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateMaterialCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateMaterialCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateMaterialCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t CreateMaterialCommand::getUndoSize() const
{
    return sizeof(CreateMaterialCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateMaterialCommand/CreatesAndSupportsUndoRedo")
{
    Database              database;
    CreateMaterialCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid",                CADacomb::GUID::random().toString() },
      {      "name",                                        "Cartilage" },
      {     "color", std::vector<Polyglot::Node>{ 0.85f, 0.80f, 0.72f } },
      {     "index",                                                  5 }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "CreateMaterial");
    CADacomb::GUID assetId(res.at("asset").get<std::string>());
    REQUIRE(database.getProject().hasAsset(assetId));

    auto material = std::dynamic_pointer_cast<MaterialResource>(database.getProject().getAsset(assetId));
    REQUIRE(material != nullptr);
    CHECK(material->getName() == "Cartilage");
    CHECK(material->getIndex() == 5u);
    CHECK(material->getColor().r == Catch::Approx(0.85f));
    CHECK(material->getColor().g == Catch::Approx(0.80f));
    CHECK(material->getColor().b == Catch::Approx(0.72f));

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(assetId));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(assetId));
}
#endif
