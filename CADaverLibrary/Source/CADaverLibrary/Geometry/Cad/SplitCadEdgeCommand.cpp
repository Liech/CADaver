#include "Geometry/Cad/SplitCadEdgeCommand.h"

#include "CADacomb/Geometry/CAD/Interface/Topology/Shape.h"
#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"
#include "Core/Database/Database.h"
#include "Geometry/Cad/CadAsset.h"

#include <exception>
#include <stdexcept>

SplitCadEdgeCommand::SplitCadEdgeCommand() {}

SplitCadEdgeCommand::~SplitCadEdgeCommand() {}

std::string SplitCadEdgeCommand::getType() const
{
    return "SplitCadEdge";
}

int SplitCadEdgeCommand::getVersion() const
{
    return 1;
}

std::string SplitCadEdgeCommand::getDescription() const
{
    return "Command: SplitCadEdge\n"
           "Version: 1\n"
           "Purpose: Splits a B-Rep edge of a CadAsset at a normalized curve parameter, inserting a new vertex.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SplitCadEdge\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"edgeId\": <integer>,\n"
           "  \"parameter\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SplitCadEdge\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

std::vector<AssetAccessRequest> SplitCadEdgeCommand::getRequiredAssets(const Database&) const
{
    return { AssetAccessRequest(assetGuid, AssetAccessMode::ExclusiveWrite) };
}

void SplitCadEdgeCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    edgeId    = static_cast<long>(node["edgeId"].asInt());
    parameter = node["parameter"].asDouble();
}

void SplitCadEdgeCommand::execute(Database& database)
{
    if (!database.getProject().hasAsset(assetGuid))
    {
        throw std::runtime_error(std::string("AssetNotFound") + ": " + ("Asset not found: " + assetGuid.toString()));
    }

    auto cadAsset = std::dynamic_pointer_cast<CadAsset>(database.getProject().getAsset(assetGuid));
    if (!cadAsset)
    {
        throw std::runtime_error(std::string("InvalidAssetType") + ": " + ("Asset is not a CadAsset: " + assetGuid.toString()));
    }

    try
    {
        CADacomb::CAD::KernelSm kernel;
        previousShape = std::shared_ptr<CADacomb::CAD::Shape>(kernel.getOperations().extrudeFaces(cadAsset->getCadShape(), {}, 0.0));
        splitShape    = std::shared_ptr<CADacomb::CAD::Shape>(kernel.getOperations().splitEdge(cadAsset->getCadShape(), edgeId, parameter));
        cadAsset->setCadShape(splitShape);
    }
    catch (const std::exception& ex)
    {
        throw std::runtime_error(std::string("SplitEdgeFailed") + ": " + ex.what());
    }
}

bool SplitCadEdgeCommand::isUndoable() const
{
    return true;
}

void SplitCadEdgeCommand::undo(Database& database)
{
    if (!previousShape || !database.getProject().hasAsset(assetGuid))
    {
        return;
    }

    auto cadAsset = std::dynamic_pointer_cast<CadAsset>(database.getProject().getAsset(assetGuid));
    if (cadAsset)
    {
        cadAsset->setCadShape(previousShape);
    }
}

void SplitCadEdgeCommand::redo(Database& database)
{
    if (!splitShape || !database.getProject().hasAsset(assetGuid))
    {
        return;
    }

    auto cadAsset = std::dynamic_pointer_cast<CadAsset>(database.getProject().getAsset(assetGuid));
    if (cadAsset)
    {
        cadAsset->setCadShape(splitShape);
    }
}

size_t SplitCadEdgeCommand::getUndoSize() const
{
    return sizeof(SplitCadEdgeCommand);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/CAD/Interface/Topology/Solid.h"
#include "CADacomb/Geometry/CAD/ShapeIndex.h"
#include "Polyglot/Node.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("SplitCadEdgeCommand/SplitEdgeAndUndoRedo")
{
    CADacomb::CAD::KernelSm kernel;
    auto                    box = kernel.getShapeBuilder().createBox(glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(10.0, 10.0, 10.0));

    auto asset = std::make_shared<CadAsset>();
    asset->setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(box)));

    CADacomb::CAD::ShapeIndex beforeIndex;
    beforeIndex.build(asset->getCadShape());
    REQUIRE(beforeIndex.getVertexCount() == 8);
    long targetEdgeId = beforeIndex.getEdgeId(0);

    Database database;
    database.getProject().addAsset(asset);

    SplitCadEdgeCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", asset->getId().toString() },
      {    "edgeId",              targetEdgeId },
      { "parameter",                       0.5 }
    }));

    REQUIRE_NOTHROW(cmd.execute(database));
    CADacomb::CAD::ShapeIndex afterIndex;
    afterIndex.build(asset->getCadShape());
    CHECK(afterIndex.getVertexCount() > 8);

    cmd.undo(database);
    CADacomb::CAD::ShapeIndex undoneIndex;
    undoneIndex.build(asset->getCadShape());
    CHECK(undoneIndex.getVertexCount() == 8);

    cmd.redo(database);
    CADacomb::CAD::ShapeIndex redoneIndex;
    redoneIndex.build(asset->getCadShape());
    CHECK(redoneIndex.getVertexCount() == afterIndex.getVertexCount());
}
#endif
