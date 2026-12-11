#pragma once

#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

// Command to query properties of a SoftBodyResource.
class GetSoftBodyCommand : public Command
{
  public:
    GetSoftBodyCommand();
    virtual ~GetSoftBodyCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::GUID asset;
};
