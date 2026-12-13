#pragma once

#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

#include <string>

// Command to query colors of a ColorTableResource.
class GetColorTableCommand : public Command
{
  public:
    GetColorTableCommand();
    virtual ~GetColorTableCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::GUID assetGuid;
};
