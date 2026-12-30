#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <glm/glm.hpp>
#include <memory>

class Asset;

// Command to convert a volumetric SVO asset to a Marching Cubes triangulation STL asset.
class ConvertSvoToStlMarchingCubesCommand final : public Command
{
  public:
    ConvertSvoToStlMarchingCubesCommand();
    virtual ~ConvertSvoToStlMarchingCubesCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual std::vector<AssetAccessRequest> getRequiredAssets(const Database& database) const override;

    virtual void setInput(const Polyglot::Node& node) override;
    virtual void execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    CADacomb::GUID              assetGuid;
    CADacomb::GUID              regionGuid;
    CADacomb::GUID              resultAssetGuid;
    std::shared_ptr<Asset>      originAsset;
    std::shared_ptr<Asset>      createdAsset;
    std::vector<CADacomb::GUID> hostRegionIds;
    glm::dmat4                  assetTransformation{ 1.0 };
    int                         targetDepth  = -1;
    bool                        deleteOrigin = false;
};
