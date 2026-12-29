#include "Core/IO/ProjectArchive.h"
#include "CADacomb/Core/Binary/Storage/ZipResourceStore.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Asset.h"
#include "Core/Database/CadaverAssetFactory.h"
#include "Core/Database/CadaverPorts.h"
#include "Core/Database/Database.h"
#include "Core/Utility/IOValueGrabber.h"

#include <cassert>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

ProjectArchive::ProjectArchive() {}

ProjectArchive::~ProjectArchive() {}

std::vector<uint8_t> ProjectArchive::saveToBytes(const Database& database) const
{
    return saveToBytes(database.getProject(), database.getCurrentTime());
}

std::vector<uint8_t> ProjectArchive::saveToBytes(const Project& project, double currentTime) const
{
    for (const auto& asset : project.getAssets())
    {
        if (asset->getType() == "Progress")
        {
            throw std::runtime_error("Cannot save project while background tasks are running");
        }
    }

    CADacomb::ZipResourceStore store;

    nlohmann::json projectJson;
    projectJson["Format"]      = "CADaverProject";
    projectJson["Version"]     = 1;
    projectJson["CurrentTime"] = currentTime;
    projectJson["Assets"]      = project.getAssetRegistry().toJson(store);
    projectJson["SceneGraph"]  = project.getSceneGraph().lock()->toJson();
    projectJson["RootAssetId"] = project.getRootAssetId().toString();

    std::string          manifestText = projectJson.dump();
    std::vector<uint8_t> manifestBytes(manifestText.begin(), manifestText.end());
    store.write("project.json", manifestBytes);

    return store.toBytes();
}

void ProjectArchive::loadFromBytes(const std::vector<uint8_t>& bytes, Database& database) const
{
    CADacomb::ZipResourceStore store;
    store.fromBytes(bytes);

    std::vector<uint8_t> manifestBytes = store.read("project.json");
    std::string          manifestText(manifestBytes.begin(), manifestBytes.end());
    nlohmann::json       projectJson = nlohmann::json::parse(manifestText);

    std::string format = projectJson.at("Format").get<std::string>();
    if (format != "CADaverProject")
    {
        throw std::runtime_error("Invalid project archive format");
    }

    assert(projectJson.at("Version").get<int>() == 1);

    CadaverAssetFactory::registerAssets();
    CadaverPorts::registerPorts();

    database.getPhysicsSimulation().reset();
    database.getProject().clear();

    database.getProject().getAssetRegistry().fromJson(projectJson.at("Assets"), store);
    database.getProject().getSceneGraph().lock()->fromJson(projectJson.at("SceneGraph"));
    database.getProject().setRootAssetId(CADacomb::GUID(projectJson.at("RootAssetId").get<std::string>()));
    database.getProject().bindSceneGraphToAssets();
    database.setCurrentTime(projectJson.at("CurrentTime").get<double>());
}

bool ProjectArchive::save(const Database& database, const Polyglot::Node& destination) const
{
    return save(database.getProject(), database.getCurrentTime(), destination);
}

bool ProjectArchive::save(const Project& project, double currentTime, const Polyglot::Node& destination) const
{
    std::vector<uint8_t> bytes = saveToBytes(project, currentTime);
    return IOValueGrabber::deliverBytes(destination, bytes);
}

bool ProjectArchive::load(const Polyglot::Node& source, Database& database) const
{
    std::vector<uint8_t> bytes = IOValueGrabber::grabBytes(source);
    if (bytes.empty())
    {
        return false;
    }

    loadFromBytes(bytes, database);
    return true;
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Resources/TextNote/TextNoteAsset.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("ProjectArchive/FullDatabaseRoundTrip")
{
    Database sourceDb;

    auto tri      = std::make_unique<CADacomb::Triangulation>();
    tri->vertices = { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(1.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0) };
    tri->indices  = { 0, 1, 2 };
    auto triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setName("TrianglePart");
    triAsset->setTriangulation(std::move(tri));
    triAsset->setVisible(false);
    sourceDb.getProject().addAsset(triAsset);
    glm::dmat4 transform = glm::translate(glm::dmat4(1.0), glm::dvec3(2.0, 3.0, 4.0));
    REQUIRE(sourceDb.getProject().setAssetTransformation(triAsset->getId(), transform));

    auto noteAsset = std::make_shared<TextNoteAsset>();
    noteAsset->setName("ProjectNote");
    noteAsset->setText("Saved state");
    sourceDb.getProject().addAsset(noteAsset);

    sourceDb.setCurrentTime(4.25);

    ProjectArchive       archive;
    std::vector<uint8_t> bytes = archive.saveToBytes(sourceDb);
    REQUIRE_FALSE(bytes.empty());

    Database restoredDb;
    archive.loadFromBytes(bytes, restoredDb);

    CHECK(restoredDb.getProject().getAssetCount() == 2);
    CHECK(restoredDb.getCurrentTime() == Catch::Approx(4.25));

    auto restoredTri = std::dynamic_pointer_cast<TriangulationAsset>(restoredDb.getProject().getAsset(triAsset->getId()));
    REQUIRE(restoredTri != nullptr);
    CHECK(restoredTri->getName() == "TrianglePart");
    CHECK(restoredTri->getVisible() == false);
    CHECK(restoredTri->getWorldTransform() == transform);

    auto restoredNote = std::dynamic_pointer_cast<TextNoteAsset>(restoredDb.getProject().getAsset(noteAsset->getId()));
    REQUIRE(restoredNote != nullptr);
    CHECK(restoredNote->getText() == "Saved state");
}

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include <filesystem>

TEST_CASE("ProjectArchive/ReplayDeterminismWithCommandSeeds")
{
    const std::string fixedGuid1 = "11111111-1111-4111-8111-111111111111";
    const std::string fixedGuid2 = "22222222-2222-4222-8222-222222222222";
    const std::string fixedGuid3 = "33333333-3333-4333-8333-333333333333";
    const std::string fixedGuid4 = "44444444-4444-4444-8444-444444444444";

    const std::vector<Polyglot::Node> commandLog = {
        {
         { "type", "ClearProject" },
         { "version", 1 },
         { "commandSeed", static_cast<int64_t>(100) },
         },
        {
         { "type", "GenerateCube" },
         { "version", 1 },
         { "assetGuid", fixedGuid1 },
         { "assetName", "CubeA" },
         { "commandSeed", static_cast<int64_t>(101) },
         },
        {
         { "type", "GenerateBox" },
         { "version", 1 },
         { "assetGuid", fixedGuid2 },
         { "assetName", "BoxB" },
         { "width", 1.5 },
         { "depth", 2.0 },
         { "height", 0.75 },
         { "commandSeed", static_cast<int64_t>(102) },
         },
        {
         { "type", "CreateConstantNumber" },
         { "version", 1 },
         { "assetGuid", fixedGuid3 },
         { "name", "Factor" },
         { "value", 3.5 },
         { "commandSeed", static_cast<int64_t>(103) },
         },
        {
         { "type", "DuplicateAsset" },
         { "version", 1 },
         { "asset", fixedGuid1 },
         { "assetGuid", fixedGuid4 },
         { "commandSeed", static_cast<int64_t>(104) },
         },
        {
         { "type", "StepTime" },
         { "version", 1 },
         { "deltaTime", 1.0 / 60.0 },
         { "mergeGuid", "" },
         { "commandSeed", static_cast<int64_t>(105) },
         },
    };

    GatedDatabase dbA;
    GatedDatabase dbB;

    for (const Polyglot::Node& cmd : commandLog)
    {
        REQUIRE_NOTHROW(dbA.execute(cmd));
        REQUIRE_NOTHROW(dbB.execute(cmd));
    }

    std::unique_ptr<ProjectReadView> viewA = dbA.getReadView();
    std::unique_ptr<ProjectReadView> viewB = dbB.getReadView();
    REQUIRE(viewA->getProject().getRootAssetId() == viewB->getProject().getRootAssetId());
    REQUIRE(viewA->getProject().getAssetCount() == viewB->getProject().getAssetCount());
    REQUIRE(viewA->getCurrentTime() == viewB->getCurrentTime());

    ProjectArchive             archive;
    const std::vector<uint8_t> bytesA = archive.saveToBytes(viewA->getProject(), viewA->getCurrentTime());
    const std::vector<uint8_t> bytesB = archive.saveToBytes(viewB->getProject(), viewB->getCurrentTime());
    viewA.reset();
    viewB.reset();

    CADacomb::ZipResourceStore storeA;
    CADacomb::ZipResourceStore storeB;
    storeA.fromBytes(bytesA);
    storeB.fromBytes(bytesB);

    const std::vector<uint8_t> manifestA = storeA.read("project.json");
    const std::vector<uint8_t> manifestB = storeB.read("project.json");
    CHECK(manifestA == manifestB);
}

TEST_CASE("ProjectArchive/AsyncReplayDeterminismWithCommandSeeds")
{
    const std::string fixedGuid1("aaaaaaaa-1111-4111-8111-aaaaaaaaaaaa");
    const std::string fixedGuid2("bbbbbbbb-2222-4222-8222-bbbbbbbbbbbb");
    const std::string fixedGuid3("cccccccc-3333-4333-8333-cccccccccccc");

    const std::vector<Polyglot::Node> commandLog = {
        {
         { "type", "GenerateCube" },
         { "version", 1 },
         { "assetGuid", fixedGuid1 },
         { "assetName", "AsyncCubeA" },
         { "commandSeed", static_cast<int64_t>(201) },
         },
        {
         { "type", "GenerateBox" },
         { "version", 1 },
         { "assetGuid", fixedGuid2 },
         { "assetName", "AsyncBoxB" },
         { "width", 1.5 },
         { "depth", 2.0 },
         { "height", 0.75 },
         { "commandSeed", static_cast<int64_t>(202) },
         },
        {
         { "type", "GenerateLandscape" },
         { "version", 1 },
         { "assetGuid", fixedGuid3 },
         { "assetName", "AsyncTerrain" },
         { "dimension", 8 },
         { "seed", 42 },
         { "octaves", 3 },
         { "frequency", 0.05 },
         { "persistence", 0.5 },
         { "lacunarity", 2.0 },
         { "baseHeightRatio", 0.4 },
         { "heightScale", 1.2 },
         { "enableCaves", false },
         { "caveFrequency", 0.04 },
         { "caveThreshold", 0.12 },
         { "solidThreshold", 0.0 },
         { "commandSeed", static_cast<int64_t>(203) },
         },
    };

    const Polyglot::Node clearCmd = {
        {        "type",               "ClearProject" },
        {     "version",                            1 },
        { "commandSeed", static_cast<int64_t>(200) }
    };

    GatedDatabase dbA;
    GatedDatabase dbB;
    REQUIRE_NOTHROW(dbA.execute(clearCmd));
    REQUIRE_NOTHROW(dbB.execute(clearCmd));

    for (const Polyglot::Node& cmd : commandLog)
    {
        auto futureA = dbA.executeAsync(cmd);
        auto futureB = dbB.executeAsync(cmd);
        REQUIRE_NOTHROW(futureA.get());
        REQUIRE_NOTHROW(futureB.get());
    }

    std::unique_ptr<ProjectReadView> viewA = dbA.getReadView();
    std::unique_ptr<ProjectReadView> viewB = dbB.getReadView();
    REQUIRE(viewA->getProject().getRootAssetId() == viewB->getProject().getRootAssetId());
    REQUIRE(viewA->getProject().getAssetCount() == viewB->getProject().getAssetCount());

    ProjectArchive             archive;
    const std::vector<uint8_t> bytesA = archive.saveToBytes(viewA->getProject(), viewA->getCurrentTime());
    const std::vector<uint8_t> bytesB = archive.saveToBytes(viewB->getProject(), viewB->getCurrentTime());
    viewA.reset();
    viewB.reset();

    CADacomb::ZipResourceStore storeA;
    CADacomb::ZipResourceStore storeB;
    storeA.fromBytes(bytesA);
    storeB.fromBytes(bytesB);

    CHECK(storeA.read("project.json") == storeB.read("project.json"));
}
#endif
