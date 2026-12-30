#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Geometry/SDF/Sdf.h"
#include "Core/Execution/Command.h"

// Updates an existing SdfResource's Formula and smoothness with undo/redo support.
class UpdateSdfAssetCommand final : public Command
{
  public:
    UpdateSdfAssetCommand();
    virtual ~UpdateSdfAssetCommand();

    virtual std::string                     getType() const override;
    virtual int                             getVersion() const override;
    virtual std::string                     getDescription() const override;
    virtual std::vector<AssetAccessRequest> getRequiredAssets(const Database& database) const override;

    virtual void setInput(const Polyglot::Node& node) override;
    virtual void execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    CADacomb::GUID assetGuid;
    CADacomb::GUID regionGuid;
    CADacomb::Sdf  previousSdf;
    CADacomb::Sdf  newSdf;
    bool           executed = false;
};
