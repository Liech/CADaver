#include "Geometry/GetProjectAABBCommand.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"
#include "Workspace/Selection/Picking/AssetRayPicker.h"
#include "Workspace/Selection/Picking/AssetRayPickerFactory.h"

#include <limits>

GetProjectAABBCommand::GetProjectAABBCommand() {}

GetProjectAABBCommand::~GetProjectAABBCommand() {}

std::string GetProjectAABBCommand::getType() const
{
    return "GetProjectAABB";
}

int GetProjectAABBCommand::getVersion() const
{
    return 1;
}

std::string GetProjectAABBCommand::getDescription() const
{
    return "Command: GetProjectAABB\n"
           "Version: 1\n"
           "Purpose: Queries the combined axis-aligned bounding box across all geometry assets in the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetProjectAABB\",\n"
           "  \"version\": 1\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetProjectAABB\",\n"
           "  \"version\": 1,\n"
           "  \"min\": [<double>, <double>, <double>],\n"
           "  \"max\": [<double>, <double>, <double>]\n"
           "}";
}

bool GetProjectAABBCommand::isReadOnly() const
{
    return true;
}

Polyglot::Node GetProjectAABBCommand::execute(Database& database)
{
    const Project&                                          project = database.getProject();
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph   = project.getSceneGraph().lock();
    std::vector<CADacomb::GUID>                             ids     = graph ? graph->getAssets(project.getRootAssetId(), true) : std::vector<CADacomb::GUID>();
    CADacomb::AABB3                                         overallBounds;
    bool                                                    foundValidBounds = false;
    AssetRayPickerFactory                                   pickerFactory;

    for (const CADacomb::GUID& id : ids)
    {
        std::shared_ptr<const Asset> asset = project.getAsset(id);
        if (!asset || !asset->getVisible())
        {
            continue;
        }

        auto picker = pickerFactory.create(asset->getType());
        if (!picker)
        {
            continue;
        }

        picker->setProject(&database.getProject());
        CADacomb::AABB3 localBounds = picker->getAABB(*asset);
        if (localBounds.getMin().x <= localBounds.getMax().x)
        {
            CADacomb::AABB3 worldBounds = localBounds.transformed(asset->getWorldTransform());
            if (!foundValidBounds)
            {
                overallBounds    = worldBounds;
                foundValidBounds = true;
            }
            else
            {
                overallBounds.expand(worldBounds);
            }
        }
    }

    if (!foundValidBounds)
    {
        return createErrorResponse("EmptyProject", "Project contains no assets with valid bounds");
    }

    return createResponse({
      { "min", std::vector<Polyglot::Node>{ overallBounds.getMin().x, overallBounds.getMin().y, overallBounds.getMin().z } },
      { "max", std::vector<Polyglot::Node>{ overallBounds.getMax().x, overallBounds.getMax().y, overallBounds.getMax().z } }
    });
}

#ifdef ISTESTPROJECT
#include "Geometry/Voxel/VoxelAsset1Bit.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("GetProjectAABBCommand/EmptyProject")
{
    Database              database;
    GetProjectAABBCommand cmd;

    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type") == "Error");
    CHECK(result.at("command") == "GetProjectAABB");
    CHECK(result.at("errorType") == "EmptyProject");
}

TEST_CASE("GetProjectAABBCommand/CombinedBounds")
{
    Database database;
    auto     a1 = std::make_shared<VoxelAsset1Bit>();
    a1->setAABB(CADacomb::AABB3(glm::vec3(-2.0f, -3.0f, -4.0f), glm::vec3(1.0f, 1.0f, 1.0f)));
    auto a2 = std::make_shared<VoxelAsset1Bit>();
    a2->setAABB(CADacomb::AABB3(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(5.0f, 6.0f, 7.0f)));
    database.getProject().addAsset(a1);
    database.getProject().addAsset(a2);
    database.getProject().setAssetTransformation(a2->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(2.0, 0.0, 0.0)));

    GetProjectAABBCommand cmd;
    nlohmann::json        result = cmd.execute(database).toJson();
    CHECK(result.at("type") == "GetProjectAABB");
    CHECK(result.at("min")[0] == -2.0);
    CHECK(result.at("min")[1] == -3.0);
    CHECK(result.at("min")[2] == -4.0);
    CHECK(result.at("max")[0] == 7.0);
    CHECK(result.at("max")[1] == 6.0);
    CHECK(result.at("max")[2] == 7.0);

    a2->setVisible(false);
    nlohmann::json hiddenResult = cmd.execute(database).toJson();
    CHECK(hiddenResult.at("type") == "GetProjectAABB");
    CHECK(hiddenResult.at("max")[0] == 1.0);
    CHECK(hiddenResult.at("max")[1] == 1.0);
    CHECK(hiddenResult.at("max")[2] == 1.0);
}
#endif
