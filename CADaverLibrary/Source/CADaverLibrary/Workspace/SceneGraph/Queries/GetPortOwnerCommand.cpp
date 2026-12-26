#include "Workspace/SceneGraph/Queries/GetPortOwnerCommand.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"

GetPortOwnerCommand::GetPortOwnerCommand() {}

GetPortOwnerCommand::~GetPortOwnerCommand() {}

std::string GetPortOwnerCommand::getType() const
{
    return "GetPortOwner";
}

int GetPortOwnerCommand::getVersion() const
{
    return 1;
}

std::string GetPortOwnerCommand::getDescription() const
{
    return "Command: GetPortOwner\n"
           "Version: 1\n"
           "Purpose: Queries the owning SceneNode GUID and optional Asset type for a given port GUID.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetPortOwner\",\n"
           "  \"version\": 1,\n"
           "  \"port\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetPortOwner\",\n"
           "  \"version\": 1,\n"
           "  \"port\": <string>,\n"
           "  \"node\": <string>,\n"
           "  \"assetType\": <string>\n"
           "}";
}

bool GetPortOwnerCommand::isReadOnly() const
{
    return true;
}

void GetPortOwnerCommand::setInput(const Polyglot::Node& input)
{
    port = CADacomb::GUID(input["port"].asString());
}

Polyglot::Node GetPortOwnerCommand::execute(Database& database)
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph   = database.getProject().getSceneGraph().lock();
    CADacomb::GUID                                          ownerId = graph->getPortOwner(port);
    if (ownerId.isEmpty())
    {
        return createErrorResponse("PortNotFound", "Port not found: " + port.toString());
    }

    std::string assetType = "";
    if (database.getProject().hasAsset(ownerId))
    {
        assetType = database.getProject().getAsset(ownerId)->getType();
    }

    return createResponse({
      {      "port",    port.toString() },
      {      "node", ownerId.toString() },
      { "assetType",          assetType }
    });
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetPortOwnerCommand/ReturnsOwnerOrPortNotFound")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);

    REQUIRE_FALSE(asset->getPorts().empty());
    CADacomb::GUID portId = asset->getPorts()[0]->getId();

    GetPortOwnerCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "port", portId.toString() }
    }));
    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "GetPortOwner");
    CHECK(res.at("port").get<std::string>() == portId.toString());
    CHECK(res.at("node").get<std::string>() == asset->getId().toString());
    CHECK(res.at("assetType").get<std::string>() == "Triangulation");

    GetPortOwnerCommand missing;
    missing.setInput(Polyglot::Node({
      { "port", CADacomb::GUID::random().toString() }
    }));
    nlohmann::json err = missing.execute(database).toJson();
    CHECK(err.at("type").get<std::string>() == "Error");
    CHECK(err.at("errorType").get<std::string>() == "PortNotFound");
}
#endif
