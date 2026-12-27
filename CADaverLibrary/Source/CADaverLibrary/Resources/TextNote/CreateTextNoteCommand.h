#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <string>

class TextNoteAsset;

// Command to create a new TextNoteAsset in the project, optionally attached to a parent node.
class CreateTextNoteCommand : public Command
{
  public:
    CreateTextNoteCommand();
    virtual ~CreateTextNoteCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    void attachToParent(Database& database) const;

    CADacomb::GUID                 assetGuid;
    std::string                    name;
    std::string                    text;
    CADacomb::GUID                 parent;
    std::shared_ptr<TextNoteAsset> createdAsset;
};
