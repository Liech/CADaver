#include "Workspace/Search/DocumentationLookup.h"

#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/Command.h"
#include "Core/Execution/CommandFactory.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Geometry/Voxel/Voxel8BitResource.h"
#include "Resources/TextNote/TextNoteAsset.h"
#include "Workspace/Search/Concept/Concept.h"
#include "Workspace/Search/Concept/ConceptFactory.h"

DocumentationLookup::DocumentationLookup() {}

DocumentationLookup::~DocumentationLookup() {}

bool DocumentationLookup::lookup(const Project& project, const std::string& category, const std::string& name, std::string& outContent, std::string& outError)
{
    if (category == "Command")
    {
        CommandFactory           factory;
        std::unique_ptr<Command> cmd = factory.create(name);
        if (cmd)
        {
            outContent = cmd->getDescription();
            return true;
        }
        outError = "Command not found: " + name;
        return false;
    }

    if (category == "Concept")
    {
        ConceptFactory           factory;
        std::shared_ptr<Concept> item = factory.create(name);
        if (item)
        {
            outContent = item->getDescription();
            return true;
        }
        outError = "Concept not found: " + name;
        return false;
    }

    if (category == "Asset")
    {
        for (const std::shared_ptr<const Asset>& asset : project.getAssets())
        {
            if (asset && (asset->getName() == name || asset->getId().toString() == name))
            {
                std::string content =
                  "Asset Name: " + asset->getName() + "\nType: " + asset->getType() + "\nGUID: " + asset->getId().toString() + "\nRevision: " + std::to_string(asset->getRevision());

                if (std::shared_ptr<const Voxel1BitResource> voxel1 = std::dynamic_pointer_cast<const Voxel1BitResource>(asset))
                {
                    uint32_t dim = voxel1->getDimension();
                    content += "\nResolution: " + std::to_string(dim) + "x" + std::to_string(dim) + "x" + std::to_string(dim);
                }
                else if (std::shared_ptr<const Voxel8BitResource> voxel8 = std::dynamic_pointer_cast<const Voxel8BitResource>(asset))
                {
                    uint32_t dim = voxel8->getDimension();
                    content += "\nResolution: " + std::to_string(dim) + "x" + std::to_string(dim) + "x" + std::to_string(dim);
                }

                if (std::shared_ptr<const TriangulationAsset> tri = std::dynamic_pointer_cast<const TriangulationAsset>(asset))
                {
                    const CADacomb::Triangulation& triangulation = tri->getTriangulation();
                    size_t                         triCount      = triangulation.indices.empty() ? (triangulation.vertices.size() / 3) : (triangulation.indices.size() / 3);
                    content += "\nTriangles: " + std::to_string(triCount);
                }

                if (std::shared_ptr<const CadAsset> cad = std::dynamic_pointer_cast<const CadAsset>(asset))
                {
                    const CADacomb::Triangulation& triangulation = cad->getTriangulation();
                    size_t                         triCount      = triangulation.indices.empty() ? (triangulation.vertices.size() / 3) : (triangulation.indices.size() / 3);
                    content += "\nTriangles: " + std::to_string(triCount);
                }

                if (std::shared_ptr<const TextNoteAsset> note = std::dynamic_pointer_cast<const TextNoteAsset>(asset))
                {
                    content += "\nContent:\n" + note->getText();
                }

                outContent = content;
                return true;
            }
        }

        outError = "Asset not found: " + name;
        return false;
    }

    if (category == "Note")
    {
        for (const std::shared_ptr<const Asset>& asset : project.getAssets())
        {
            std::shared_ptr<const TextNoteAsset> note = std::dynamic_pointer_cast<const TextNoteAsset>(asset);
            if (note && (note->getName() == name || note->getId().toString() == name))
            {
                outContent = "Note Name: " + note->getName() + "\nNote GUID: " + note->getId().toString() + "\n\nContent:\n" + note->getText();
                return true;
            }
        }

        outError = "Note not found: " + name;
        return false;
    }

    outError = "Invalid documentation category: " + category;
    return false;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("DocumentationLookup/CommandConceptAndAsset")
{
    Project project;
    auto    note = std::make_shared<TextNoteAsset>("Hello doc");
    note->setName("MyNote");
    project.addAsset(note);

    std::string content;
    std::string error;
    REQUIRE(DocumentationLookup::lookup(project, "Command", "CreateTextNote", content, error));
    CHECK_FALSE(content.empty());

    REQUIRE(DocumentationLookup::lookup(project, "Concept", "STEP", content, error));
    CHECK_FALSE(content.empty());

    REQUIRE(DocumentationLookup::lookup(project, "Note", "MyNote", content, error));
    CHECK(content.find("Hello doc") != std::string::npos);

    CHECK_FALSE(DocumentationLookup::lookup(project, "Command", "NoSuchCommand", content, error));
}
#endif
