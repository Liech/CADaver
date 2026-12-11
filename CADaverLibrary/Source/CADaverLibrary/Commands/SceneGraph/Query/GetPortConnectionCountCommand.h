#pragma once

#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

// Command to query the number of active connections attached to a specific port GUID.
class GetPortConnectionCountCommand : public Command
{
  public:
    GetPortConnectionCountCommand();
    virtual ~GetPortConnectionCountCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void           setInput(const Polyglot::Node& input) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::GUID port;
};
