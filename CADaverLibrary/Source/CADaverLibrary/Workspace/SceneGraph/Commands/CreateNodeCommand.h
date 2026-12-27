#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <string>

class NodeAsset;

// Creates a new NodeAsset in the project and optionally attaches it under a parent node's Base port.
class CreateNodeCommand : public Command
{
  public:
    CreateNodeCommand();
    virtual ~CreateNodeCommand();

    std::string    getType() const override;
    int            getVersion() const override;
    std::string    getDescription() const override;
    bool           isReadOnly() const override;
    void           setInput(const Polyglot::Node& input) override;
    Polyglot::Node execute(Database& database) override;

    bool   isUndoable() const override;
    void   undo(Database& database) override;
    void   redo(Database& database) override;
    size_t getUndoSize() const override;

  private:
    void attachToParent(Database& database) const;

    CADacomb::GUID             assetGuid;
    std::string                name;
    CADacomb::GUID             parent;
    std::shared_ptr<NodeAsset> createdAsset;
};
