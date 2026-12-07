#include "Commands/SceneGraph/UpdateConnectionLocalOffsetCommand.h"

#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Database/Asset.h"
#include "Database/Database.h"
#include "Database/Project.h"
#include "Utility/MatrixJson.h"

UpdateConnectionLocalOffsetCommand::UpdateConnectionLocalOffsetCommand() {}

UpdateConnectionLocalOffsetCommand::~UpdateConnectionLocalOffsetCommand() {}

std::string UpdateConnectionLocalOffsetCommand::getType() const
{
    return "UpdateConnectionLocalOffset";
}

int UpdateConnectionLocalOffsetCommand::getVersion() const
{
    return 1;
}

std::string UpdateConnectionLocalOffsetCommand::getDescription() const
{
    return "Command: UpdateConnectionLocalOffset\n"
           "Version: 1\n"
           "Purpose: Updates the localOffset 4x4 matrix of an existing PortConnection.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateConnectionLocalOffset\",\n"
           "  \"version\": 1,\n"
           "  \"connection\": <string>,\n"
           "  \"localOffset\": [<16 doubles>]\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateConnectionLocalOffset\",\n"
           "  \"version\": 1\n"
           "}";
}

void UpdateConnectionLocalOffsetCommand::setInput(const Polyglot::Node& input)
{
    connection  = CADacomb::GUID(input["connection"].asString());
    localOffset = MatrixJson::fromJson(input["localOffset"].toJson());
}

nlohmann::json UpdateConnectionLocalOffsetCommand::execute(Database& database)
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph>     graph    = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> existing = graph->getConnection(connection).lock();
    if (!existing)
    {
        return createErrorResponse("ConnectionNotFound", "Connection not found: " + connection.toString());
    }

    previousLocalOffset = existing->getLocalOffset();
    childNode           = existing->getChildNodeId();

    if (!database.getProject().getAssetRegistry().updateConnectionLocalOffset(connection, localOffset))
    {
        return createErrorResponse("ConnectionNotFound", "Connection not found: " + connection.toString());
    }

    std::shared_ptr<Asset> childAsset = database.getProject().getAsset(childNode);
    if (childAsset)
    {
        childAsset->markModified();
    }

    return createResponse();
}

bool UpdateConnectionLocalOffsetCommand::isUndoable() const
{
    return true;
}

void UpdateConnectionLocalOffsetCommand::undo(Database& database)
{
    database.getProject().getAssetRegistry().updateConnectionLocalOffset(connection, previousLocalOffset);

    std::shared_ptr<Asset> childAsset = database.getProject().getAsset(childNode);
    if (childAsset)
    {
        childAsset->markModified();
    }
}

void UpdateConnectionLocalOffsetCommand::redo(Database& database)
{
    database.getProject().getAssetRegistry().updateConnectionLocalOffset(connection, localOffset);

    std::shared_ptr<Asset> childAsset = database.getProject().getAsset(childNode);
    if (childAsset)
    {
        childAsset->markModified();
    }
}

size_t UpdateConnectionLocalOffsetCommand::getUndoSize() const
{
    return sizeof(UpdateConnectionLocalOffsetCommand);
}

bool UpdateConnectionLocalOffsetCommand::isMergeable() const
{
    return true;
}

bool UpdateConnectionLocalOffsetCommand::merge(const Command& other)
{
    const UpdateConnectionLocalOffsetCommand* otherCmd = dynamic_cast<const UpdateConnectionLocalOffsetCommand*>(&other);
    if (!otherCmd || otherCmd->connection != connection)
    {
        return false;
    }

    if (getMergeGuid().isEmpty() || otherCmd->getMergeGuid() != getMergeGuid())
    {
        return false;
    }

    localOffset = otherCmd->localOffset;
    return true;
}

#ifdef ISTESTPROJECT
#include "Database/Asset/Geometry/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("UpdateConnectionLocalOffsetCommand/UpdateUndoRedoAndMerge")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph>     graph      = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> attachment = graph->getParentAttachment(asset->getId()).lock();
    REQUIRE(attachment != nullptr);

    glm::dmat4     firstOffset  = glm::translate(glm::dmat4(1.0), glm::dvec3(1.0, 2.0, 3.0));
    glm::dmat4     secondOffset = glm::translate(glm::dmat4(1.0), glm::dvec3(4.0, 5.0, 6.0));
    CADacomb::GUID mergeId      = CADacomb::GUID::random();

    UpdateConnectionLocalOffsetCommand cmd1;
    cmd1.setMergeGuid(mergeId);
    cmd1.setInput(Polyglot::Node({
      {  "connection",  attachment->getId().toString() },
      { "localOffset", MatrixJson::toJson(firstOffset) }
    }));
    CHECK(cmd1.execute(database).at("type").get<std::string>() == "UpdateConnectionLocalOffset");
    CHECK(asset->getWorldTransform() == firstOffset);

    UpdateConnectionLocalOffsetCommand cmd2;
    cmd2.setMergeGuid(mergeId);
    cmd2.setInput(Polyglot::Node({
      {  "connection",   attachment->getId().toString() },
      { "localOffset", MatrixJson::toJson(secondOffset) }
    }));
    CHECK(cmd2.execute(database).at("type").get<std::string>() == "UpdateConnectionLocalOffset");
    CHECK(asset->getWorldTransform() == secondOffset);

    CHECK(cmd1.merge(cmd2));
    cmd1.undo(database);
    CHECK(asset->getWorldTransform() == glm::dmat4(1.0));
    cmd1.redo(database);
    CHECK(asset->getWorldTransform() == secondOffset);
}
#endif
