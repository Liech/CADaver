#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <cstdint>
#include <memory>
#include <vector>

class Asset;

// Command to convert an SdfResource or CurveSdfResource into a Voxel1BitResource linked into the same host BoxRegionAsset(s).
class ConvertSdfToSvoCommand final : public Command
{
  public:
    ConvertSdfToSvoCommand();
    virtual ~ConvertSdfToSvoCommand();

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
    std::shared_ptr<Asset>      createdResource;
    std::shared_ptr<Asset>      originAsset;
    std::vector<CADacomb::GUID> hostRegionIds;
    CADacomb::GUID              assetGuid;
    CADacomb::GUID              regionGuid;
    CADacomb::GUID              resultAssetGuid;
    uint32_t                    dimension    = 64;
    bool                        deleteOrigin = false;
};
