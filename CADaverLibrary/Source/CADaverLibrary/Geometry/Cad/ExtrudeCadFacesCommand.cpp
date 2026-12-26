#include "Geometry/Cad/ExtrudeCadFacesCommand.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Shape.h"
#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"
#include "Core/Database/Database.h"
#include "Geometry/Cad/CadAsset.h"

#include <cmath>
#include <exception>

ExtrudeCadFacesCommand::ExtrudeCadFacesCommand() {}

ExtrudeCadFacesCommand::~ExtrudeCadFacesCommand() {}

std::string ExtrudeCadFacesCommand::getType() const
{
    return "ExtrudeCadFaces";
}

int ExtrudeCadFacesCommand::getVersion() const
{
    return 1;
}

std::string ExtrudeCadFacesCommand::getDescription() const
{
    return "Command: ExtrudeCadFaces\n"
           "Version: 1\n"
           "Purpose: Extrudes selected B-Rep faces of a CadAsset along their outward normals (positive adds material, negative cuts).\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ExtrudeCadFaces\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"faceIndices\": [<integer>, ...],\n"
           "  \"distance\": <number>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ExtrudeCadFaces\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool ExtrudeCadFacesCommand::isReadOnly() const
{
    return false;
}

std::vector<CADacomb::GUID> ExtrudeCadFacesCommand::getRequiredAssets(const Database&) const
{
    return { assetGuid };
}

void ExtrudeCadFacesCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    distance  = node["distance"].asDouble();

    faceIndices.clear();
    nlohmann::json indicesJson = node["faceIndices"].toJson();
    for (const auto& item : indicesJson)
    {
        faceIndices.push_back(item.get<size_t>());
    }
}

Polyglot::Node ExtrudeCadFacesCommand::execute(Database& database)
{
    if (!database.getProject().hasAsset(assetGuid))
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto cadAsset = std::dynamic_pointer_cast<CadAsset>(database.getProject().getAsset(assetGuid));
    if (!cadAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a CadAsset: " + assetGuid.toString());
    }

    if (faceIndices.empty())
    {
        return createErrorResponse("InvalidInput", "No face indices provided for extrusion.");
    }

    if (std::abs(distance) < 1e-9)
    {
        return createErrorResponse("InvalidInput", "Extrusion distance must be non-zero.");
    }

    try
    {
        CADacomb::CAD::KernelSm kernel;
        previousShape = std::shared_ptr<CADacomb::CAD::Shape>(kernel.getOperations().extrudeFaces(cadAsset->getCadShape(), {}, 0.0));
        extrudedShape = std::shared_ptr<CADacomb::CAD::Shape>(kernel.getOperations().extrudeFaces(cadAsset->getCadShape(), faceIndices, distance));
        cadAsset->setCadShape(extrudedShape);
        database.getSelection().clear();
    }
    catch (const std::exception& ex)
    {
        return createErrorResponse("ExtrusionFailed", ex.what());
    }

    return createResponse({
      { "assetGuid", assetGuid.toString() }
    });
}

bool ExtrudeCadFacesCommand::isUndoable() const
{
    return true;
}

void ExtrudeCadFacesCommand::undo(Database& database)
{
    if (!previousShape || !database.getProject().hasAsset(assetGuid))
    {
        return;
    }

    auto cadAsset = std::dynamic_pointer_cast<CadAsset>(database.getProject().getAsset(assetGuid));
    if (cadAsset)
    {
        cadAsset->setCadShape(previousShape);
        database.getSelection().clear();
    }
}

void ExtrudeCadFacesCommand::redo(Database& database)
{
    if (!extrudedShape || !database.getProject().hasAsset(assetGuid))
    {
        return;
    }

    auto cadAsset = std::dynamic_pointer_cast<CadAsset>(database.getProject().getAsset(assetGuid));
    if (cadAsset)
    {
        cadAsset->setCadShape(extrudedShape);
        database.getSelection().clear();
    }
}

size_t ExtrudeCadFacesCommand::getUndoSize() const
{
    return sizeof(ExtrudeCadFacesCommand);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/CAD/Interface/Topology/Solid.h"
#include "Polyglot/Node.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ExtrudeCadFacesCommand/ExtrudeBoxFaceAndUndoRedo")
{
    CADacomb::CAD::KernelSm kernel;
    auto                    box = kernel.getShapeBuilder().createBox(glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(2.0, 2.0, 2.0));

    auto asset = std::make_shared<CadAsset>();
    asset->setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(box)));

    Database database;
    database.getProject().addAsset(asset);

    CADacomb::AABB3 beforeBounds = asset->getCadShape().getAABB();
    double          beforeVolume = (beforeBounds.getMax().x - beforeBounds.getMin().x) * (beforeBounds.getMax().y - beforeBounds.getMin().y) * (beforeBounds.getMax().z - beforeBounds.getMin().z);
    CHECK(beforeVolume == Catch::Approx(8.0).margin(1e-3));

    ExtrudeCadFacesCommand cmd;
    cmd.setInput(Polyglot::Node({
      {   "assetGuid", asset->getId().toString() },
      { "faceIndices",                     { 0 } },
      {    "distance",                       3.0 }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "ExtrudeCadFaces");

    CADacomb::AABB3 afterBounds = asset->getCadShape().getAABB();
    double          afterVolume = (afterBounds.getMax().x - afterBounds.getMin().x) * (afterBounds.getMax().y - afterBounds.getMin().y) * (afterBounds.getMax().z - afterBounds.getMin().z);
    CHECK(afterVolume == Catch::Approx(20.0).margin(1e-2));

    cmd.undo(database);
    CADacomb::AABB3 undoneBounds = asset->getCadShape().getAABB();
    double          undoneVolume = (undoneBounds.getMax().x - undoneBounds.getMin().x) * (undoneBounds.getMax().y - undoneBounds.getMin().y) * (undoneBounds.getMax().z - undoneBounds.getMin().z);
    CHECK(undoneVolume == Catch::Approx(8.0).margin(1e-3));

    cmd.redo(database);
    CADacomb::AABB3 redoneBounds = asset->getCadShape().getAABB();
    double          redoneVolume = (redoneBounds.getMax().x - redoneBounds.getMin().x) * (redoneBounds.getMax().y - redoneBounds.getMin().y) * (redoneBounds.getMax().z - redoneBounds.getMin().z);
    CHECK(redoneVolume == Catch::Approx(20.0).margin(1e-2));
}

TEST_CASE("ExtrudeCadFacesCommand/CutEntireSolidReturnsErrorAndKeepsAssetIntact")
{
    CADacomb::CAD::KernelSm kernel;
    auto                    box = kernel.getShapeBuilder().createBox(glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(2.0, 2.0, 2.0));

    auto asset = std::make_shared<CadAsset>();
    asset->setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(box)));

    Database database;
    database.getProject().addAsset(asset);

    ExtrudeCadFacesCommand cmd;
    cmd.setInput(Polyglot::Node({
      {   "assetGuid", asset->getId().toString() },
      { "faceIndices",                     { 0 } },
      {    "distance",                      -5.0 }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "Error");
    CHECK(!asset->getCadShape().getChildren().empty());
}
#endif
