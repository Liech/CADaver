#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Math/Interpolation/ColorGradient.h"
#include "Core/Execution/Command.h"

#include <string>

// Command to update the stops, interpolation curve, and color space of a ColorGradientAsset.
class UpdateColorGradientCommand : public Command
{
  public:
    UpdateColorGradientCommand();
    virtual ~UpdateColorGradientCommand();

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
    CADacomb::GUID                         assetGuid;
    CADacomb::Interpolation::ColorGradient newColorGradient;
    CADacomb::Interpolation::ColorGradient previousColorGradient;
    bool                                   executed = false;
};
