#pragma once

#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

// Read-only command returning a CurveAsset's kind, control points, closed flag, and interpolate flag.
class GetCurveAssetCommand : public Command
{
  public:
    GetCurveAssetCommand();
    virtual ~GetCurveAssetCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::GUID assetGuid;
};
