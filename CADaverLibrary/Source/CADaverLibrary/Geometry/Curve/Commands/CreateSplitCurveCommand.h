#pragma once

#include "CADacomb/Geometry/CAD/Curve/CurveSplitMode.h"
#include "Core/Execution/Command.h"

#include <cstddef>
#include <memory>
#include <string>

class SplitCurveAsset;

// Command to create a new SplitCurveAsset in the project.
class CreateSplitCurveCommand : public Command
{
  public:
    CreateSplitCurveCommand();
    virtual ~CreateSplitCurveCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    CADacomb::GUID                   assetGuid;
    std::string                      name;
    CADacomb::CAD::CurveSplitMode    mode     = CADacomb::CAD::CurveSplitMode::FixedCount;
    size_t                           count    = 8;
    double                           distance = 1.0;
    std::shared_ptr<SplitCurveAsset> createdAsset;
};
