#include "Workspace/Project/ClearProjectCommand.h"

#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"

ClearProjectCommand::ClearProjectCommand() {}

ClearProjectCommand::~ClearProjectCommand() {}

std::string ClearProjectCommand::getType() const
{
    return "ClearProject";
}

int ClearProjectCommand::getVersion() const
{
    return 1;
}

std::string ClearProjectCommand::getDescription() const
{
    return "Command: ClearProject\n"
           "Version: 1\n"
           "Purpose: Clears all assets from the current project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ClearProject\",\n"
           "  \"version\": 1\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ClearProject\",\n"
           "  \"version\": 1\n"
           "}";
}

bool ClearProjectCommand::isReadOnly() const
{
    return false;
}

Polyglot::Node ClearProjectCommand::execute(Database& database)
{
    clearedAssets = database.getProject().getAssets();
    clearedTransformations.clear();
    clearedTransformations.reserve(clearedAssets.size());
    for (const auto& asset : clearedAssets)
    {
        clearedTransformations.push_back(asset->getWorldTransform());
    }

    database.getProject().clear();

    return createResponse();
}

bool ClearProjectCommand::isUndoable() const
{
    return !clearedAssets.empty();
}

void ClearProjectCommand::undo(Database& database)
{
    auto& project = database.getProject();
    project.clear();
    for (size_t i = 0; i < clearedAssets.size(); i++)
    {
        project.addAsset(clearedAssets[i]);
        project.setAssetTransformation(clearedAssets[i]->getId(), clearedTransformations[i]);
    }
}

void ClearProjectCommand::redo(Database& database)
{
    database.getProject().clear();
}

size_t ClearProjectCommand::getUndoSize() const
{
    size_t size = sizeof(ClearProjectCommand) + clearedTransformations.size() * sizeof(glm::dmat4);
    for (const auto& asset : clearedAssets)
    {
        if (asset)
        {
            size += asset->getSizeInBytes();
        }
    }
    return size;
}
