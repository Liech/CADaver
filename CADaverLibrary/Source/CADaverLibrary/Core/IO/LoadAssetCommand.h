#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"
#include "Polyglot/Node.h"

#include <memory>
#include <string>
#include <vector>

class Asset;

// Loads any supported asset (Cad, Triangulation, Voxel) into the project.
class LoadAssetCommand : public Command
{
  public:
    LoadAssetCommand();
    virtual ~LoadAssetCommand();

    virtual std::string    getType() const override;
    virtual int            getVersion() const override;
    virtual std::string    getDescription() const override;
    virtual bool           isReadOnly() const override;
    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    void linkBundle(Database& database) const;

    CADacomb::GUID                      assetGuid;
    std::string                         name;
    std::string                         assetType;
    Polyglot::Node                      source;
    std::vector<std::shared_ptr<Asset>> createdAssets;
};
