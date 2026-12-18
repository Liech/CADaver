#include "Core/Execution/UndoContainer.h"

#include "Core/Execution/Command.h"

UndoContainer::UndoContainer(std::unique_ptr<Command> commandInput)
  : command(std::move(commandInput))
{
}

UndoContainer::~UndoContainer() {}

std::string UndoContainer::getType() const
{
    return command->getType();
}

size_t UndoContainer::getUndoSize() const
{
    return command->getUndoSize();
}

bool UndoContainer::isMergeable() const
{
    return command->isMergeable();
}

const CADacomb::GUID& UndoContainer::getMergeGuid() const
{
    return command->getMergeGuid();
}

bool UndoContainer::merge(const UndoContainer& other)
{
    return command->merge(*other.command);
}

void UndoContainer::undo(Database& database)
{
    command->undo(database);
}

void UndoContainer::redo(Database& database)
{
    command->redo(database);
}
