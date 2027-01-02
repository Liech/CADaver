#include "Geometry/Cad/SplitCadFaceCommand.h"

#include "CADacomb/Geometry/CAD/Interface/Topology/Shape.h"
#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"
#include "Core/Database/Database.h"
#include "Geometry/Cad/CadAsset.h"

#include <exception>
#include <stdexcept>

SplitCadFaceCommand::SplitCadFaceCommand() {}

SplitCadFaceCommand::~SplitCadFaceCommand() {}

std::string SplitCadFaceCommand::getType() const
{
    return "SplitCadFace";
}

int SplitCadFaceCommand::getVersion() const
{
    return 1;
}

std::string SplitCadFaceCommand::getDescription() const
{
    return "Command: SplitCadFace\n"
           "Version: 1\n"
           "Purpose: Connects two B-Rep vertices on a shared face of a CadAsset with a line, splitting the face.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SplitCadFace\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"faceId\": <integer>,\n"
           "  \"vertexIdA\": <integer>,\n"
           "  \"vertexIdB\": <integer>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SplitCadFace\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

std::vector<AssetAccessRequest> SplitCadFaceCommand::getRequiredAssets(const Database&) const
{
    return { AssetAccessRequest(assetGuid, AssetAccessMode::ExclusiveWrite) };
}

void SplitCadFaceCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    faceId    = static_cast<long>(node["faceId"].asInt());
    vertexIdA = static_cast<long>(node["vertexIdA"].asInt());
    vertexIdB = static_cast<long>(node["vertexIdB"].asInt());
}

void SplitCadFaceCommand::execute(Database& database)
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
        splitShape    = std::shared_ptr<CADacomb::CAD::Shape>(kernel.getOperations().splitFace(cadAsset->getCadShape(), faceId, vertexIdA, vertexIdB));
        cadAsset->setCadShape(splitShape);
    }
    catch (const std::exception& ex)
    {
        throw std::runtime_error(std::string("SplitFaceFailed") + ": " + ex.what());
    }
}

bool SplitCadFaceCommand::isUndoable() const
{
    return true;
}

void SplitCadFaceCommand::undo(Database& database)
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

void SplitCadFaceCommand::redo(Database& database)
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

size_t SplitCadFaceCommand::getUndoSize() const
{
    return sizeof(SplitCadFaceCommand);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/CAD/Interface/Topology/Edge.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Face.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Shell.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Solid.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Vertex.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Wire.h"
#include "CADacomb/Geometry/CAD/ShapeIndex.h"
#include "Polyglot/Node.h"

#include <catch2/catch_test_macros.hpp>
#include <unordered_set>

TEST_CASE("SplitCadFaceCommand/SplitFaceAndUndoRedo")
{
    CADacomb::CAD::KernelSm kernel;
    auto                    box = kernel.getShapeBuilder().createBox(glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(10.0, 10.0, 10.0));

    auto asset = std::make_shared<CadAsset>();
    asset->setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(box)));

    const auto* solid = dynamic_cast<const CADacomb::CAD::Solid*>(&asset->getCadShape());
    REQUIRE(solid != nullptr);
    auto shells = solid->getShells();
    auto faces  = shells[0]->getFaces();
    auto wires  = faces[0]->getWires();
    auto edges  = wires[0]->getEdges();
    REQUIRE(edges.size() == 4);

    long edgeIdA = edges[0]->getStableId();
    long edgeIdB = 0;
    long v0s     = edges[0]->getStart()->getStableId();
    long v0e     = edges[0]->getEnd()->getStableId();
    for (size_t i = 1; i < edges.size(); i++)
    {
        long s = edges[i]->getStart()->getStableId();
        long e = edges[i]->getEnd()->getStableId();
        if (s != v0s && s != v0e && e != v0s && e != v0e)
        {
            edgeIdB = edges[i]->getStableId();
            break;
        }
    }
    REQUIRE(edgeIdA != 0);
    REQUIRE(edgeIdB != 0);

    CADacomb::CAD::ShapeIndex origIndex;
    origIndex.build(asset->getCadShape());
    std::unordered_set<long> origVertices;
    for (size_t i = 0; i < origIndex.getVertexCount(); i++)
    {
        origVertices.insert(origIndex.getVertexId(i));
    }

    auto afterA = std::shared_ptr<CADacomb::CAD::Shape>(kernel.getOperations().splitEdge(asset->getCadShape(), edgeIdA, 0.5));
    auto afterB = std::shared_ptr<CADacomb::CAD::Shape>(kernel.getOperations().splitEdge(*afterA, edgeIdB, 0.5));
    asset->setCadShape(afterB);

    CADacomb::CAD::ShapeIndex splitVertIndex;
    splitVertIndex.build(asset->getCadShape());
    std::vector<long> newVerts;
    for (size_t i = 0; i < splitVertIndex.getVertexCount(); i++)
    {
        long id = splitVertIndex.getVertexId(i);
        if (origVertices.find(id) == origVertices.end())
        {
            newVerts.push_back(id);
        }
    }
    REQUIRE(newVerts.size() >= 2);

    Database database;
    database.getProject().addAsset(asset);

    SplitCadFaceCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", asset->getId().toString() },
      {    "faceId",                         0 },
      { "vertexIdA",               newVerts[0] },
      { "vertexIdB",               newVerts[1] }
    }));

    REQUIRE_NOTHROW(cmd.execute(database));
    std::unordered_set<long> afterFaces(asset->getTriangleFaceIds().begin(), asset->getTriangleFaceIds().end());
    CHECK(afterFaces.size() == 7);

    cmd.undo(database);
    std::unordered_set<long> undoneFaces(asset->getTriangleFaceIds().begin(), asset->getTriangleFaceIds().end());
    CHECK(undoneFaces.size() == 6);

    cmd.redo(database);
    std::unordered_set<long> redoneFaces(asset->getTriangleFaceIds().begin(), asset->getTriangleFaceIds().end());
    CHECK(redoneFaces.size() == 7);
}
#endif
