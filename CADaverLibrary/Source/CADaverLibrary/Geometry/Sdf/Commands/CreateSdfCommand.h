#pragma once

#include "CADacomb/Math/Formula/Formula.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <string>

class Asset;

// Command to create a link-only SdfResource without creating a host BoxRegionAsset.
class CreateSdfCommand final : public Command
{
  public:
    CreateSdfCommand();
    virtual ~CreateSdfCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void setInput(const Polyglot::Node& node) override;
    virtual void execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    std::shared_ptr<Asset> createdResource;
    CADacomb::GUID         assetGuid;
    CADacomb::Formula      formula;
    std::string            assetName = "Sdf";
};
