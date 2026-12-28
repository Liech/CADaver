#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"
#include "Polyglot/Node.h"

#include <string>
#include <vector>

// Saves any supported asset (Cad, Triangulation, Voxel) from the project to a file path or callback.
class SaveAssetCommand : public Command
{
  public:
    SaveAssetCommand();
    virtual ~SaveAssetCommand();

    virtual std::string                     getType() const override;
    virtual int                             getVersion() const override;
    virtual std::string                     getDescription() const override;
    virtual bool                            isReadOnly() const override;
    virtual std::vector<AssetAccessRequest> getRequiredAssets(const Database& database) const override;
    virtual void                            setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node                  execute(Database& database) override;

  private:
    CADacomb::GUID assetGuid;
    Polyglot::Node destination;
};
