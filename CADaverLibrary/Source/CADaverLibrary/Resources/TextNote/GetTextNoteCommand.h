#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

// Command to query name and text content of a TextNoteAsset.
class GetTextNoteCommand : public Command
{
  public:
    GetTextNoteCommand();
    virtual ~GetTextNoteCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::GUID asset;
};
