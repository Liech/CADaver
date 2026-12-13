#pragma once

#include "CADacomb/Interpolation/ColorGradient.h"
#include "Execution/Command.h"

#include <memory>
#include <string>

class ColorGradientAsset;

// Command to create a new ColorGradientAsset in the project.
class CreateColorGradientCommand : public Command
{
  public:
    CreateColorGradientCommand();
    virtual ~CreateColorGradientCommand();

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
    static CADacomb::Interpolation::ColorInterpolation parseColorSpace(const Polyglot::Node& node);
    static CADacomb::Interpolation::Color              parseColor(const Polyglot::Node& node);

    std::string                            name;
    CADacomb::Interpolation::ColorGradient colorGradient;
    std::shared_ptr<ColorGradientAsset>    createdAsset;
};
