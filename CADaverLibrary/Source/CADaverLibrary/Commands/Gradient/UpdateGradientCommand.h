#pragma once

#include "CADacomb/Interpolation/Gradient.h"
#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

#include <string>

// Command to update the stops and interpolation curve of a GradientAsset.
class UpdateGradientCommand : public Command
{
  public:
    UpdateGradientCommand();
    virtual ~UpdateGradientCommand();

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
    static CADacomb::Interpolation::InterpolationCurve parseInterpolation(const Polyglot::Node& node);

    CADacomb::GUID                    assetGuid;
    CADacomb::Interpolation::Gradient newGradient;
    CADacomb::Interpolation::Gradient previousGradient;
    bool                              executed = false;
};
