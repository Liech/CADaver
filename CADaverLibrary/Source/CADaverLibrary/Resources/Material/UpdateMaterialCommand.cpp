#include "Resources/Material/UpdateMaterialCommand.h"

#include "Core/Database/Database.h"
#include "Resources/Material/MaterialResource.h"

#include <algorithm>

UpdateMaterialCommand::UpdateMaterialCommand() {}

UpdateMaterialCommand::~UpdateMaterialCommand() {}

std::string UpdateMaterialCommand::getType() const
{
    return "UpdateMaterial";
}

int UpdateMaterialCommand::getVersion() const
{
    return 1;
}

std::string UpdateMaterialCommand::getDescription() const
{
    return "Command: UpdateMaterial\n"
           "Version: 1\n"
           "Purpose: Updates the color and table index of a MaterialResource.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateMaterial\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"color\": [<float>, <float>, <float>],\n"
           "  \"index\": <int>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateMaterial\",\n"
           "  \"version\": 1\n"
           "}";
}

bool UpdateMaterialCommand::isReadOnly() const
{
    return false;
}

void UpdateMaterialCommand::setInput(const Polyglot::Node& input)
{
    assetGuid                              = CADacomb::GUID(input["assetGuid"].asString());
    const std::vector<Polyglot::Node>& col = input["color"].asArray();
    newColor                               = glm::vec3(col[0].asFloat(), col[1].asFloat(), col[2].asFloat());
    int rawIndex                           = std::clamp(input["index"].asInt(), 0, 255);
    newIndex                               = static_cast<uint8_t>(rawIndex);
}

Polyglot::Node UpdateMaterialCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto material = std::dynamic_pointer_cast<MaterialResource>(found);
    if (!material)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a MaterialResource: " + assetGuid.toString());
    }

    previousColor = material->getColor();
    previousIndex = material->getIndex();
    material->setColor(newColor);
    material->setIndex(newIndex);
    executed = true;

    return createResponse();
}

bool UpdateMaterialCommand::isUndoable() const
{
    return executed;
}

void UpdateMaterialCommand::undo(Database& database)
{
    auto material = std::dynamic_pointer_cast<MaterialResource>(database.getProject().getAsset(assetGuid));
    if (material)
    {
        material->setColor(previousColor);
        material->setIndex(previousIndex);
    }
}

void UpdateMaterialCommand::redo(Database& database)
{
    auto material = std::dynamic_pointer_cast<MaterialResource>(database.getProject().getAsset(assetGuid));
    if (material)
    {
        material->setColor(newColor);
        material->setIndex(newIndex);
    }
}

size_t UpdateMaterialCommand::getUndoSize() const
{
    return sizeof(UpdateMaterialCommand);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("UpdateMaterialCommand/UpdatesAndSupportsUndoRedo")
{
    Database database;
    auto     material = std::make_shared<MaterialResource>();
    material->setName("Tendon");
    material->setColor(glm::vec3(0.5f, 0.5f, 0.5f));
    material->setIndex(2u);
    database.getProject().addAsset(material);

    UpdateMaterialCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid",                    material->getId().toString() },
      {     "color", std::vector<Polyglot::Node>{ 0.9f, 0.2f, 0.1f } },
      {     "index",                                              17 }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "UpdateMaterial");
    CHECK(material->getIndex() == 17u);
    CHECK(material->getColor().r == Catch::Approx(0.9f));

    cmd.undo(database);
    CHECK(material->getIndex() == 2u);
    CHECK(material->getColor().r == Catch::Approx(0.5f));

    cmd.redo(database);
    CHECK(material->getIndex() == 17u);
    CHECK(material->getColor().r == Catch::Approx(0.9f));
}
#endif
