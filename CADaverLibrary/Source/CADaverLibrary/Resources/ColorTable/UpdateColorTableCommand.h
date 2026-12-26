#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Math/Interpolation/Color.h"
#include "Core/Execution/Command.h"

#include <string>
#include <vector>

// Command to replace the colors of an existing ColorTableResource.
class UpdateColorTableCommand : public Command
{
  public:
    UpdateColorTableCommand();
    virtual ~UpdateColorTableCommand();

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
    std::vector<CADacomb::Interpolation::Color> previousColors;
    std::vector<CADacomb::Interpolation::Color> newColors;
    bool                                        executed = false;
};
