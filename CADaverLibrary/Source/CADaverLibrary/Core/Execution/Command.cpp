#include "Core/Execution/Command.h"

#include "Core/Execution/ErrorResult.h"

Command::Command() {}

Command::~Command() {}

std::vector<AssetAccessRequest> Command::getRequiredAssets(const Database&) const
{
    return {};
}

void Command::setInput(const Polyglot::Node&) {}

bool Command::isUndoable() const
{
    return false;
}

void Command::undo(Database&) {}

void Command::redo(Database&) {}

size_t Command::getUndoSize() const
{
    return sizeof(Command);
}

bool Command::isMergeable() const
{
    return false;
}

bool Command::merge(const Command&)
{
    return false;
}

const CADacomb::GUID& Command::getMergeGuid() const
{
    return mergeGuid;
}

void Command::setMergeGuid(const CADacomb::GUID& guid)
{
    mergeGuid = guid;
}

Polyglot::Node Command::createResponse(const Polyglot::Node& payload) const
{
    std::map<std::string, Polyglot::Node> result;
    result["type"]    = getType();
    result["version"] = getVersion();
    if (payload.isMap())
    {
        for (const auto& entry : payload.asMap())
        {
            result[entry.first] = entry.second;
        }
    }
    return Polyglot::Node(result);
}

Polyglot::Node Command::createErrorResponse(const std::string& errorType, const std::string& message) const
{
    return ErrorResult(getType(), errorType, message).toNode();
}
