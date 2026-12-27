#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Math/Interpolation/Color.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <string>
#include <vector>

class ColorTableResource;

// Command to create a new ColorTableResource in the project.
class CreateColorTableCommand : public Command
{
  public:
    CreateColorTableCommand();
    virtual ~CreateColorTableCommand();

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
    CADacomb::GUID                              assetGuid;
    std::string                                 name;
    std::vector<CADacomb::Interpolation::Color> colors;
    std::shared_ptr<ColorTableResource>         createdAsset;
};
