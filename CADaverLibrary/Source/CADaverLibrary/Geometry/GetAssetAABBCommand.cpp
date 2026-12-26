#include "Geometry/GetAssetAABBCommand.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"
#include "Workspace/Selection/Picking/AssetRayPicker.h"
#include "Workspace/Selection/Picking/AssetRayPickerFactory.h"

GetAssetAABBCommand::GetAssetAABBCommand() {}

GetAssetAABBCommand::~GetAssetAABBCommand() {}

std::string GetAssetAABBCommand::getType() const
{
    return "GetAssetAABB";
}

int GetAssetAABBCommand::getVersion() const
{
    return 1;
}

std::string GetAssetAABBCommand::getDescription() const
{
    return "Command: GetAssetAABB\n"
           "Version: 1\n"
           "Purpose: Queries the axis-aligned bounding box (min and max corners) of any geometry asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetAssetAABB\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetAssetAABB\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"min\": [<double>, <double>, <double>],\n"
           "  \"max\": [<double>, <double>, <double>]\n"
           "}";
}

bool GetAssetAABBCommand::isReadOnly() const
{
    return true;
}

void GetAssetAABBCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
}

Polyglot::Node GetAssetAABBCommand::execute(Database& database)
{
    std::shared_ptr<Asset> foundAsset = database.getProject().getAsset(assetGuid);
    if (!foundAsset)
    {
        return createErrorResponse("AssetNotFound", "Asset not found");
    }

    CADacomb::AABB3       worldBounds;
    AssetRayPickerFactory pickerFactory;
    auto                  picker = pickerFactory.create(foundAsset->getType());
    if (picker)
    {
        picker->setProject(&database.getProject());
        CADacomb::AABB3 localBounds = picker->getAABB(*foundAsset);
        if (localBounds.getMin().x <= localBounds.getMax().x)
        {
            worldBounds = localBounds.transformed(foundAsset->getWorldTransform());
        }
    }

    return createResponse({
      { "assetGuid",                                                                        foundAsset->getId().toString() },
      {       "min", std::vector<Polyglot::Node>{ worldBounds.getMin().x, worldBounds.getMin().y, worldBounds.getMin().z } },
      {       "max", std::vector<Polyglot::Node>{ worldBounds.getMax().x, worldBounds.getMax().y, worldBounds.getMax().z } }
    });
}

#ifdef ISTESTPROJECT
#include "Geometry/Voxel/VoxelAsset1Bit.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("GetAssetAABBCommand/NotFound")
{
    Database            database;
    GetAssetAABBCommand cmd;
    cmd.setInput({
      {      "type",                      "GetAssetAABB" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() }
    });

    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type") == "Error");
    CHECK(result.at("command") == "GetAssetAABB");
    CHECK(result.at("errorType") == "AssetNotFound");
}

TEST_CASE("GetAssetAABBCommand/VoxelAABB")
{
    Database database;
    auto     voxelAsset = std::make_shared<VoxelAsset1Bit>();
    voxelAsset->setName("BoxModel");
    voxelAsset->setAABB(CADacomb::AABB3(glm::vec3(-5, -5, -5), glm::vec3(5, 5, 5)));
    database.getProject().addAsset(voxelAsset);
    database.getProject().setAssetTransformation(voxelAsset->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(10.0, 0.0, 0.0)));

    GetAssetAABBCommand cmd;
    cmd.setInput({
      {      "type",                 "GetAssetAABB" },
      {   "version",                              1 },
      { "assetGuid", voxelAsset->getId().toString() }
    });

    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type") == "GetAssetAABB");
    CHECK(result.at("min")[0] == 5.0);
    CHECK(result.at("max")[0] == 15.0);
}
#endif
