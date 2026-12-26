#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

// Command to update the scalar value of a ConstantNumberAsset.
class UpdateConstantNumberCommand : public Command
{
  public:
    UpdateConstantNumberCommand();
    virtual ~UpdateConstantNumberCommand();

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
    CADacomb::GUID assetGuid;
    double         newValue      = 0.0;
    double         previousValue = 0.0;
    bool           executed      = false;
};
