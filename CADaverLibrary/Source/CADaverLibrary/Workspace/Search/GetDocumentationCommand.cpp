#include "Workspace/Search/GetDocumentationCommand.h"

#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"
#include "Core/Database/ProgressBarAsset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/Command.h"
#include "Core/Execution/CommandFactory.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "Geometry/Voxel/VoxelAsset8Bit.h"
#include "Resources/TextNote/TextNoteAsset.h"
#include "Workspace/Search/Concept/Concept.h"
#include "Workspace/Search/Concept/ConceptFactory.h"

GetDocumentationCommand::GetDocumentationCommand()
  : category("")
  , name("")
{
}

GetDocumentationCommand::~GetDocumentationCommand() {}

std::string GetDocumentationCommand::getType() const
{
    return "GetDocumentation";
}

int GetDocumentationCommand::getVersion() const
{
    return 1;
}

std::string GetDocumentationCommand::getDescription() const
{
    return "Command: GetDocumentation\n"
           "Version: 1\n"
           "Purpose: Retrieves full documentation, JSON input/output schema, or complete text for a command, concept, asset, or note.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetDocumentation\",\n"
           "  \"version\": 1,\n"
           "  \"category\": \"Command\" | \"Concept\" | \"Asset\" | \"Note\",\n"
           "  \"name\": \"<string>\"\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetDocumentation\",\n"
           "  \"version\": 1,\n"
           "  \"category\": \"<string>\",\n"
           "  \"name\": \"<string>\",\n"
           "  \"content\": \"<string>\"\n"
           "}";
}

bool GetDocumentationCommand::isReadOnly() const
{
    return true;
}

void GetDocumentationCommand::setInput(const Polyglot::Node& node)
{
    category = node["category"].asString();
    name     = node["name"].asString();
}

Polyglot::Node GetDocumentationCommand::execute(Database& database)
{

    if (category == "Command")
    {
        CommandFactory factory;
        auto           cmd = factory.create(name);
        if (cmd)
        {
            return createResponse({
              { "category",              category },
              {     "name",                  name },
              {  "content", cmd->getDescription() }
            });
        }
        return createErrorResponse("NotFound", "Command not found: " + name);
    }

    if (category == "Concept")
    {
        ConceptFactory factory;
        auto           item = factory.create(name);
        if (item)
        {
            return createResponse({
              { "category",               category },
              {     "name",                   name },
              {  "content", item->getDescription() }
            });
        }
        return createErrorResponse("NotFound", "Concept not found: " + name);
    }

    if (category == "Asset")
    {
        const auto& assets = database.getProject().getAssets();
        for (const auto& asset : assets)
        {
            if (asset && (asset->getName() == name || asset->getId().toString() == name))
            {
                std::string content =
                  "Asset Name: " + asset->getName() + "\n" + "Type: " + asset->getType() + "\n" + "GUID: " + asset->getId().toString() + "\n" + "Revision: " + std::to_string(asset->getRevision());

                if (auto voxel1 = std::dynamic_pointer_cast<const VoxelAsset1Bit>(asset))
                {
                    uint32_t dim = voxel1->getDimension();
                    content += "\nResolution: " + std::to_string(dim) + "x" + std::to_string(dim) + "x" + std::to_string(dim);
                }
                else if (auto voxel8 = std::dynamic_pointer_cast<const VoxelAsset8Bit>(asset))
                {
                    uint32_t dim = voxel8->getDimension();
                    content += "\nResolution: " + std::to_string(dim) + "x" + std::to_string(dim) + "x" + std::to_string(dim);
                }

                auto tri = std::dynamic_pointer_cast<const TriangulationAsset>(asset);
                if (tri)
                {
                    const auto& triangulation = tri->getTriangulation();
                    size_t      triCount      = triangulation.indices.empty() ? (triangulation.vertices.size() / 3) : (triangulation.indices.size() / 3);
                    content += "\nTriangles: " + std::to_string(triCount);
                }

                auto cad = std::dynamic_pointer_cast<const CadAsset>(asset);
                if (cad)
                {
                    const auto& triangulation = cad->getTriangulation();
                    size_t      triCount      = triangulation.indices.empty() ? (triangulation.vertices.size() / 3) : (triangulation.indices.size() / 3);
                    content += "\nTriangles: " + std::to_string(triCount);
                }

                auto note = std::dynamic_pointer_cast<const TextNoteAsset>(asset);
                if (note)
                {
                    content += "\nContent:\n" + note->getText();
                }

                return createResponse({
                  { "category", category },
                  {     "name",     name },
                  {  "content",  content }
                });
            }
        }

        return createErrorResponse("NotFound", "Asset not found: " + name);
    }

    if (category == "Note")
    {
        const auto& assets = database.getProject().getAssets();
        for (const auto& asset : assets)
        {
            auto note = std::dynamic_pointer_cast<const TextNoteAsset>(asset);
            if (note && (note->getName() == name || note->getId().toString() == name))
            {
                std::string content = "Note Name: " + note->getName() + "\n" + "Note GUID: " + note->getId().toString() + "\n\n" + "Content:\n" + note->getText();
                return createResponse({
                  { "category", category },
                  {     "name",     name },
                  {  "content",  content }
                });
            }
        }

        return createErrorResponse("NotFound", "Note not found: " + name);
    }

    return createErrorResponse("InvalidCategory", "Invalid documentation category: " + category);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetDocumentationCommand/CommandAndConcept")
{
    Database                db;
    GetDocumentationCommand cmd;

    nlohmann::json cmdInput = {
        {     "type", "GetDocumentation" },
        {  "version",                  1 },
        { "category",          "Command" },
        {     "name",   "CreateTextNote" }
    };
    cmd.setInput(cmdInput);
    nlohmann::json cmdRes = cmd.execute(db).toJson();

    REQUIRE(cmdRes.at("type") == "GetDocumentation");
    REQUIRE(!cmdRes.at("content").get<std::string>().empty());

    nlohmann::json conceptInput = {
        {     "type", "GetDocumentation" },
        {  "version",                  1 },
        { "category",          "Concept" },
        {     "name",             "STEP" }
    };
    cmd.setInput(conceptInput);
    nlohmann::json conceptRes = cmd.execute(db).toJson();

    REQUIRE(conceptRes.at("type") == "GetDocumentation");
    REQUIRE(!conceptRes.at("content").get<std::string>().empty());

    nlohmann::json notFoundInput = {
        {     "type",  "GetDocumentation" },
        {  "version",                   1 },
        { "category",           "Command" },
        {     "name", "UnknownCommandXYZ" }
    };
    cmd.setInput(notFoundInput);
    nlohmann::json notFoundRes = cmd.execute(db).toJson();
    REQUIRE(notFoundRes.at("type") == "Error");
    REQUIRE(notFoundRes.at("command") == "GetDocumentation");
    REQUIRE(notFoundRes.at("errorType") == "NotFound");
}
#endif
