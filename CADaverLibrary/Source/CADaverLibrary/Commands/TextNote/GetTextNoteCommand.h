#pragma once

#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

// Command to query name and text content of a TextNoteAsset.
class GetTextNoteCommand : public Command
{
  public:
    GetTextNoteCommand();
    virtual ~GetTextNoteCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::GUID asset;
};
