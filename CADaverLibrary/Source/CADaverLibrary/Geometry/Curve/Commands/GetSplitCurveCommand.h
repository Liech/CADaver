#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <string>

// Command to query configuration, linked inputs, and evaluated sub-curve info of a SplitCurveAsset.
class GetSplitCurveCommand : public Command
{
  public:
    GetSplitCurveCommand();
    virtual ~GetSplitCurveCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::GUID assetGuid;
};
