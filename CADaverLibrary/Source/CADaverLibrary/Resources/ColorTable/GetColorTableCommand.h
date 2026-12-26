#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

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
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::GUID assetGuid;
};
