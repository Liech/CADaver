#include "Commands/SceneGraph/UpdateConnectionParametersCommand.h"

#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Database/Asset.h"
#include "Database/Database.h"
#include "Database/Project.h"

UpdateConnectionParametersCommand::UpdateConnectionParametersCommand() {}

UpdateConnectionParametersCommand::~UpdateConnectionParametersCommand() {}

std::string UpdateConnectionParametersCommand::getType() const
{
    return "UpdateConnectionParameters";
}

int UpdateConnectionParametersCommand::getVersion() const
{
    return 1;
}

std::string UpdateConnectionParametersCommand::getDescription() const
{
    return "Command: UpdateConnectionParameters\n"
           "Version: 1\n"
           "Purpose: Updates parent and child parameters of an existing PortConnection.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateConnectionParameters\",\n"
           "  \"version\": 1,\n"
           "  \"connection\": <string>,\n"
           "  \"parentParameters\": [<double>, ...],\n"
           "  \"childParameters\": [<double>, ...]\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateConnectionParameters\",\n"
           "  \"version\": 1\n"
           "}";
}

void UpdateConnectionParametersCommand::setInput(const Polyglot::Node& input)
{
    connection       = CADacomb::GUID(input["connection"].asString());
    parentParameters = input["parentParameters"].toJson().get<std::vector<double>>();
    childParameters  = input["childParameters"].toJson().get<std::vector<double>>();
}

nlohmann::json UpdateConnectionParametersCommand::execute(Database& database)
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph>     graph    = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> existing = graph->getConnection(connection).lock();
    if (!existing)
    {
        return createErrorResponse("ConnectionNotFound", "Connection not found: " + connection.toString());
    }

    previousParentParameters = existing->getParentParameters();
    previousChildParameters  = existing->getChildParameters();
    childNode                = existing->getChildNodeId();

    if (!database.getProject().getAssetRegistry().updateConnectionParameters(connection, parentParameters, childParameters))
    {
        return createErrorResponse("InvalidParameters", "Connection parameters do not match port dimensions");
    }

    std::shared_ptr<Asset> childAsset = database.getProject().getAsset(childNode);
    if (childAsset)
    {
        childAsset->markModified();
    }

    return createResponse();
}

bool UpdateConnectionParametersCommand::isUndoable() const
{
    return true;
}

void UpdateConnectionParametersCommand::undo(Database& database)
{
    database.getProject().getAssetRegistry().updateConnectionParameters(connection, previousParentParameters, previousChildParameters);

    std::shared_ptr<Asset> childAsset = database.getProject().getAsset(childNode);
    if (childAsset)
    {
        childAsset->markModified();
    }
}

void UpdateConnectionParametersCommand::redo(Database& database)
{
    database.getProject().getAssetRegistry().updateConnectionParameters(connection, parentParameters, childParameters);

    std::shared_ptr<Asset> childAsset = database.getProject().getAsset(childNode);
    if (childAsset)
    {
        childAsset->markModified();
    }
}

size_t UpdateConnectionParametersCommand::getUndoSize() const
{
    return sizeof(UpdateConnectionParametersCommand) + (parentParameters.size() + childParameters.size() + previousParentParameters.size() + previousChildParameters.size()) * sizeof(double);
}

bool UpdateConnectionParametersCommand::isMergeable() const
{
    return true;
}

bool UpdateConnectionParametersCommand::merge(const Command& other)
{
    const UpdateConnectionParametersCommand* otherCmd = dynamic_cast<const UpdateConnectionParametersCommand*>(&other);
    if (!otherCmd || otherCmd->connection != connection)
    {
        return false;
    }

    if (getMergeGuid().isEmpty() || otherCmd->getMergeGuid() != getMergeGuid())
    {
        return false;
    }

    parentParameters = otherCmd->parentParameters;
    childParameters  = otherCmd->childParameters;
    return true;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/SceneGraph/Port/MatrixPort.h"
#include "Database/Asset/Geometry/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("UpdateConnectionParametersCommand/UpdateUndoRedoAndMerge")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph>     graph      = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> attachment = graph->getParentAttachment(asset->getId()).lock();
    REQUIRE(attachment != nullptr);

    glm::dmat4          firstTransform  = glm::translate(glm::dmat4(1.0), glm::dvec3(1.0, 2.0, 3.0));
    glm::dmat4          secondTransform = glm::translate(glm::dmat4(1.0), glm::dvec3(7.0, 8.0, 9.0));
    std::vector<double> firstParams     = CADacomb::SceneGraph::MatrixPort::toParameters(firstTransform);
    std::vector<double> secondParams    = CADacomb::SceneGraph::MatrixPort::toParameters(secondTransform);
    CADacomb::GUID      mergeId         = CADacomb::GUID::random();

    UpdateConnectionParametersCommand cmd1;
    cmd1.setMergeGuid(mergeId);
    cmd1.setInput(Polyglot::Node({
      {       "connection", attachment->getId().toString() },
      { "parentParameters",                    firstParams },
      {  "childParameters",        nlohmann::json::array() }
    }));
    nlohmann::json res1 = cmd1.execute(database);
    CHECK(res1.at("type").get<std::string>() == "UpdateConnectionParameters");
    CHECK(asset->getWorldTransform() == firstTransform);

    UpdateConnectionParametersCommand cmd2;
    cmd2.setMergeGuid(mergeId);
    cmd2.setInput(Polyglot::Node({
      {       "connection", attachment->getId().toString() },
      { "parentParameters",                   secondParams },
      {  "childParameters",        nlohmann::json::array() }
    }));
    nlohmann::json res2 = cmd2.execute(database);
    CHECK(res2.at("type").get<std::string>() == "UpdateConnectionParameters");
    CHECK(asset->getWorldTransform() == secondTransform);

    CHECK(cmd1.merge(cmd2));

    cmd1.undo(database);
    CHECK(asset->getWorldTransform() == glm::dmat4(1.0));

    cmd1.redo(database);
    CHECK(asset->getWorldTransform() == secondTransform);
}
#endif
