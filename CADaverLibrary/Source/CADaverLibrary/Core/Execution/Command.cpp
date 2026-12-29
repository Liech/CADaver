#include "Core/Execution/Command.h"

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
