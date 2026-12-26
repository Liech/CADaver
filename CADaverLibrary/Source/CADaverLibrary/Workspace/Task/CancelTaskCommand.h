#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

// Command to cancel an in-progress background task.
class CancelTaskCommand : public Command
{
  public:
    CancelTaskCommand();
    virtual ~CancelTaskCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::GUID taskGuid;
};
