#pragma once

#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

// Command to query the owning SceneNode and optional Asset type for a given port GUID.
class GetPortOwnerCommand : public Command
{
  public:
    GetPortOwnerCommand();
    virtual ~GetPortOwnerCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void           setInput(const Polyglot::Node& input) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::GUID port;
};
