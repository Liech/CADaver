#pragma once

#include "CADacomb/CAD/Curve/CurveSplitMode.h"
#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

#include <cstddef>
#include <string>

// Command to update the split mode, count, and distance parameters of a SplitCurveAsset.
class UpdateSplitCurveCommand : public Command
{
  public:
    UpdateSplitCurveCommand();
    virtual ~UpdateSplitCurveCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    static CADacomb::CAD::CurveSplitMode parseMode(const Polyglot::Node& node);

    CADacomb::GUID                assetGuid;
    CADacomb::CAD::CurveSplitMode newMode          = CADacomb::CAD::CurveSplitMode::FixedCount;
    size_t                        newCount         = 8;
    double                        newDistance      = 1.0;
    CADacomb::CAD::CurveSplitMode previousMode     = CADacomb::CAD::CurveSplitMode::FixedCount;
    size_t                        previousCount    = 8;
    double                        previousDistance = 1.0;
    bool                          executed         = false;
};
