#include "Geometry/Triangulation/Commands/CalculateConnectedComponentsCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/Clustering.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"
#include "Geometry/Triangulation/Attributes/FaceValuesResource.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Workspace/Selection/SelectionEntry.h"

CalculateConnectedComponentsCommand::CalculateConnectedComponentsCommand() {}

CalculateConnectedComponentsCommand::~CalculateConnectedComponentsCommand() {}

std::string CalculateConnectedComponentsCommand::getType() const
{
    return "CalculateConnectedComponents";
}

int CalculateConnectedComponentsCommand::getVersion() const
{
    return 1;
}

std::string CalculateConnectedComponentsCommand::getDescription() const
{
    return "Command: CalculateConnectedComponents\n"
           "Version: 1\n"
           "Purpose: Computes connected components of a TriangulationAsset, attaches a FaceValuesComponent, and selects it for display.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CalculateConnectedComponents\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": \"<string>\",\n"
           "  \"resultAssetGuid\": \"<string>\",\n"
           "  \"name\": \"<string, optional>\"\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CalculateConnectedComponents\",\n"
           "  \"version\": 1,\n"
           "  \"componentGuid\": \"<string>\",\n"
           "  \"componentCount\": <int>\n"
           "}";
}

bool CalculateConnectedComponentsCommand::isReadOnly() const
{
    return false;
}

std::vector<CADacomb::GUID> CalculateConnectedComponentsCommand::getRequiredAssets(const Database&) const
{
    return { assetGuid };
}

void CalculateConnectedComponentsCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = CADacomb::GUID(node["assetGuid"].asString());
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    name            = node["name"].asString();
}

Polyglot::Node CalculateConnectedComponentsCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(2, "Calculating connected components");

    auto asset = database.getProject().getAsset(assetGuid);
    if (!asset)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto triAsset = std::dynamic_pointer_cast<TriangulationAsset>(asset);
    if (!triAsset)
    {
        return createErrorResponse("IncompatibleAsset", "Asset is not a Triangulation asset: " + assetGuid.toString());
    }

    const CADacomb::Triangulation&   tri          = triAsset->getTriangulation();
    size_t                           numTriangles = tri.indices.size() / 3;
    std::vector<std::vector<size_t>> patches      = CADacomb::Clustering::cluster(tri, [](size_t, size_t, const CADacomb::Triangulation&) { return true; });
    if (bar.isCanceled())
    {
        return createErrorResponse("Canceled", "Connected components calculation was canceled");
    }
    bar.addProgress(1);

    std::vector<nlohmann::json> values;
    values.reserve(patches.size());
    std::vector<uint32_t> faceValueIndices(numTriangles, 0);

    {
        CADacomb::ProgressBar assignBar(patches.size(), "Assigning component values");
        for (size_t patchIdx = 0; patchIdx < patches.size(); patchIdx++)
        {
            if (assignBar.isCanceled())
            {
                return createErrorResponse("Canceled", "Connected components calculation was canceled");
            }
            values.push_back({
              {   "cluster",                 patchIdx },
              { "faceCount", patches[patchIdx].size() }
            });

            for (size_t faceIdx : patches[patchIdx])
            {
                if (faceIdx < numTriangles)
                {
                    faceValueIndices[faceIdx] = static_cast<uint32_t>(patchIdx);
                }
            }
            assignBar.addProgress(1);
        }
    }
    bar.addProgress(1);

    addedResource = std::make_shared<FaceValuesResource>();
    addedResource->setId(resultAssetGuid);
    addedResource->setName(name.empty() ? "Connected Components" : name);
    addedResource->setValues(values);
    addedResource->setFaceValueIndices(faceValueIndices);
    addedResource->setMetadata({
      { "componentCount", patches.size() },
      {      "faceCount",   numTriangles }
    });

    Project& project = database.getProject();
    project.addAsset(addedResource);
    project.linkResource(assetGuid, addedResource->getId(), "FaceValues");

    CADacomb::GUID compGuid = addedResource->getId();

    previousSelection = database.getSelection();
    SelectionEntry entry;
    entry.setTargetGuid(compGuid);
    database.getSelection().select(entry);

    return createResponse({
      {  "componentGuid", compGuid.toString() },
      { "componentCount",      patches.size() }
    });
}

bool CalculateConnectedComponentsCommand::isUndoable() const
{
    return true;
}

void CalculateConnectedComponentsCommand::undo(Database& database)
{
    if (addedResource)
    {
        database.getProject().removeAsset(addedResource->getId());
        database.getSelection() = previousSelection;
    }
}

void CalculateConnectedComponentsCommand::redo(Database& database)
{
    if (addedResource)
    {
        Project& project = database.getProject();
        if (project.hasAsset(assetGuid))
        {
            project.addAsset(addedResource);
            project.linkResource(assetGuid, addedResource->getId(), "FaceValues");
            SelectionEntry entry;
            entry.setTargetGuid(addedResource->getId());
            database.getSelection().select(entry);
        }
    }
}

size_t CalculateConnectedComponentsCommand::getUndoSize() const
{
    return sizeof(CalculateConnectedComponentsCommand) + (addedResource ? addedResource->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include "Geometry/Cad/CadAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("CalculateConnectedComponentsCommand/FindsDisconnectedTrianglesAndSelectsComponent")
{
    Database database;
    auto     tri  = std::make_unique<CADacomb::Triangulation>();
    tri->vertices = {
        { 0.0, 0.0, 0.0 },
        { 1.0, 0.0, 0.0 },
        { 0.0, 1.0, 0.0 },
        { 1.0, 1.0, 0.0 },
        { 5.0, 0.0, 0.0 },
        { 6.0, 0.0, 0.0 },
        { 5.0, 1.0, 0.0 }
    };
    tri->indices = { 0, 1, 2, 1, 3, 2, 4, 5, 6 };

    auto triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setTriangulation(std::move(tri));
    database.getProject().addAsset(triAsset);

    CalculateConnectedComponentsCommand cmd;
    cmd.setInput(Polyglot::Node({
      {       "assetGuid",        triAsset->getId().toString() },
      { "resultAssetGuid", CADacomb::GUID::random().toString() },
      {            "name",                                  "" }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "CalculateConnectedComponents");
    CHECK(res.at("componentCount").get<size_t>() == 2);

    CADacomb::GUID compGuid(res.at("componentGuid").get<std::string>());
    auto           comp = std::dynamic_pointer_cast<FaceValuesResource>(database.getProject().getLinkedAsset(triAsset->getId(), "FaceValues"));
    REQUIRE(comp != nullptr);
    CHECK(comp->getId() == compGuid);
    CHECK(comp->getValues().size() == 2);
    CHECK(comp->getFaceValueIndices() == std::vector<uint32_t>{ 0, 0, 1 });
    CHECK(database.getSelection().isSelected(compGuid) == true);

    cmd.undo(database);
    CHECK(database.getProject().getAsset(compGuid) == nullptr);
    CHECK(database.getProject().getLinkedAsset(triAsset->getId(), "FaceValues") == nullptr);
    CHECK(database.getSelection().isSelected(compGuid) == false);

    cmd.redo(database);
    CHECK(database.getProject().getAsset(compGuid) != nullptr);
    CHECK(database.getProject().getLinkedAsset(triAsset->getId(), "FaceValues") != nullptr);
    CHECK(database.getSelection().isSelected(compGuid) == true);
}

TEST_CASE("CalculateConnectedComponentsCommand/RejectsNonTriangulationAsset")
{
    Database database;
    auto     cadAsset = std::make_shared<CadAsset>();
    database.getProject().addAsset(cadAsset);

    CalculateConnectedComponentsCommand cmd;
    cmd.setInput(Polyglot::Node({
      {       "assetGuid",        cadAsset->getId().toString() },
      { "resultAssetGuid", CADacomb::GUID::random().toString() },
      {            "name",                                  "" }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "Error");
    CHECK(res.at("errorType").get<std::string>() == "IncompatibleAsset");
}
#endif
