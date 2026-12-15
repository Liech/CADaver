#pragma once

#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

// Read-only command resolving all linked Number and Gradient uniform bindings for an SdfAsset.
class GetSdfBindingsCommand : public Command
{
  public:
    GetSdfBindingsCommand();
    virtual ~GetSdfBindingsCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::GUID assetGuid;
};
