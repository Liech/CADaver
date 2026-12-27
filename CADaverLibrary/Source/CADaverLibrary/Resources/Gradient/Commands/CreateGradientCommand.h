#pragma once

#include "CADacomb/Math/Interpolation/Gradient.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <string>

class GradientAsset;

// Command to create a new GradientAsset in the project.
class CreateGradientCommand : public Command
{
  public:
    CreateGradientCommand();
    virtual ~CreateGradientCommand();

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
    CADacomb::GUID                    assetGuid;
    std::string                       name;
    CADacomb::Interpolation::Gradient gradient;
    std::shared_ptr<GradientAsset>    createdAsset;
};
