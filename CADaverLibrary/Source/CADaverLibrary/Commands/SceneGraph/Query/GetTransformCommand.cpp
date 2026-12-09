#include "Commands/SceneGraph/Query/GetTransformCommand.h"

#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Database/Database.h"
#include "Database/Project.h"
#include "Utility/MatrixJson.h"

GetTransformCommand::GetTransformCommand() {}

GetTransformCommand::~GetTransformCommand() {}

std::string GetTransformCommand::getType() const
{
    return "GetTransform";
}

int GetTransformCommand::getVersion() const
{
    return 1;
}

std::string GetTransformCommand::getDescription() const
{
    return "Command: GetTransform\n"
           "Version: 1\n"
           "Purpose: Returns the 4x4 world transformation matrix of a SceneNode.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetTransform\",\n"
           "  \"version\": 1,\n"
           "  \"node\": <string>\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetTransform\",\n"
           "  \"version\": 1,\n"
           "  \"transform\": [<double> x16, column-major]\n"
           "}";
}

void GetTransformCommand::setInput(const Polyglot::Node& input)
{
    node = CADacomb::GUID(input["node"].asString());
}

nlohmann::json GetTransformCommand::execute(Database& database)
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph     = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  sceneNode = graph->getNode(node).lock();
    if (!sceneNode)
    {
        return createErrorResponse("NodeNotFound", "Node not found: " + node.toString());
    }

    return createResponse({
      { "transform", MatrixJson::toJson(graph->getWorldTransform(node)) }
    });
}

#ifdef ISTESTPROJECT
#include "Database/Asset/Geometry/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("GetTransformCommand/ReturnsWorldTransformOrNodeNotFound")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);

    glm::dmat4 expected = glm::translate(glm::dmat4(1.0), glm::dvec3(1.0, 2.0, 3.0));
    REQUIRE(database.getProject().setAssetTransformation(asset->getId(), expected));

    GetTransformCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "node", asset->getId().toString() }
    }));
    nlohmann::json res = cmd.execute(database);
    CHECK(res.at("type").get<std::string>() == "GetTransform");
    CHECK(MatrixJson::fromJson(res.at("transform")) == expected);

    GetTransformCommand missing;
    missing.setInput(Polyglot::Node({
      { "node", CADacomb::GUID::random().toString() }
    }));
    nlohmann::json err = missing.execute(database);
    CHECK(err.at("type").get<std::string>() == "Error");
    CHECK(err.at("errorType").get<std::string>() == "NodeNotFound");
}
#endif
