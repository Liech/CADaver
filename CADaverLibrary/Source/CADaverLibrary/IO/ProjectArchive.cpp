#include "IO/ProjectArchive.h"

#include "CADacomb/Scene/Storage/ZipResourceStore.h"
#include "Database/Asset.h"
#include "Database/Asset/CadaverAssetFactory.h"
#include "Database/Database.h"
#include "Database/Port/CadaverPorts.h"
#include "Utility/IOValueGrabber.h"

#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

ProjectArchive::ProjectArchive() {}

ProjectArchive::~ProjectArchive() {}

std::vector<uint8_t> ProjectArchive::saveToBytes(const Database& database) const
{
    for (const auto& asset : database.getProject().getAssets())
    {
        if (asset->getType() == "Progress")
        {
            throw std::runtime_error("Cannot save project while background tasks are running");
        }
    }

    CADacomb::Scene::ZipResourceStore store;

    nlohmann::json projectJson;
    projectJson["Format"]        = "CADaverProject";
    projectJson["Version"]       = 1;
    projectJson["CurrentTime"]   = database.getCurrentTime();
    projectJson["Selection"]     = database.getSelection().toJson();
    projectJson["AssetRegistry"] = database.getProject().getAssetRegistry().toJson(store);

    std::string          manifestText = projectJson.dump();
    std::vector<uint8_t> manifestBytes(manifestText.begin(), manifestText.end());
    store.write("project.json", manifestBytes);

    return store.toBytes();
}

void ProjectArchive::loadFromBytes(const std::vector<uint8_t>& bytes, Database& database) const
{
    CADacomb::Scene::ZipResourceStore store;
    store.fromBytes(bytes);

    std::vector<uint8_t> manifestBytes = store.read("project.json");
    std::string          manifestText(manifestBytes.begin(), manifestBytes.end());
    nlohmann::json       projectJson = nlohmann::json::parse(manifestText);

    std::string format = projectJson.at("Format").get<std::string>();
    if (format != "CADaverProject")
    {
        throw std::runtime_error("Invalid project archive format");
    }

    int version = projectJson.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported project archive version");
    }

    CadaverAssetFactory               assetFactory;
    CADacomb::SceneGraph::PortFactory portFactory = CadaverPorts::createPortFactory();

    database.getPhysicsSimulation().reset();
    database.getSelection().clear();
    database.getProject().clear();

    database.getProject().getAssetRegistry().fromJson(projectJson.at("AssetRegistry"), assetFactory, portFactory, store);
    database.getSelection().fromJson(projectJson.at("Selection"));
    database.setCurrentTime(projectJson.at("CurrentTime").get<double>());
}

bool ProjectArchive::save(const Database& database, const Polyglot::Node& destination) const
{
    std::vector<uint8_t> bytes = saveToBytes(database);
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
#include "Database/Asset/Geometry/TriangulationAsset.h"
#include "Database/Asset/TextNoteAsset.h"
#include "Database/Selection/SelectionEntry.h"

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

    SelectionEntry selectionEntry;
    selectionEntry.setTargetGuid(triAsset->getId());
    sourceDb.getSelection().select(selectionEntry);
    sourceDb.setCurrentTime(4.25);

    ProjectArchive       archive;
    std::vector<uint8_t> bytes = archive.saveToBytes(sourceDb);
    REQUIRE_FALSE(bytes.empty());

    Database restoredDb;
    archive.loadFromBytes(bytes, restoredDb);

    CHECK(restoredDb.getProject().getAssetCount() == 2);
    CHECK(restoredDb.getCurrentTime() == Catch::Approx(4.25));
    CHECK(restoredDb.getSelection().isSelected(triAsset->getId()));

    auto restoredTri = std::dynamic_pointer_cast<TriangulationAsset>(restoredDb.getProject().getAsset(triAsset->getId()));
    REQUIRE(restoredTri != nullptr);
    CHECK(restoredTri->getName() == "TrianglePart");
    CHECK(restoredTri->getVisible() == false);
    CHECK(restoredTri->getWorldTransform() == transform);

    auto restoredNote = std::dynamic_pointer_cast<TextNoteAsset>(restoredDb.getProject().getAsset(noteAsset->getId()));
    REQUIRE(restoredNote != nullptr);
    CHECK(restoredNote->getText() == "Saved state");
}
#endif
