#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

class TriangulationAsset;

// Splits a TriangulationAsset's FaceValuesComponent clustering into separate TriangulationAssets.
class SplitClustersToAssetsCommand final : public Command
{
  public:
    SplitClustersToAssetsCommand();
    virtual ~SplitClustersToAssetsCommand();

    std::string getType() const override;
    int         getVersion() const override;
    std::string getDescription() const override;

    std::vector<AssetAccessRequest> getRequiredAssets(const Database& database) const override;

    void setInput(const Polyglot::Node& node) override;
    void execute(Database& database) override;

    bool   isUndoable() const override;
    void   undo(Database& database) override;
    void   redo(Database& database) override;
    size_t getUndoSize() const override;

  private:
    CADacomb::GUID                                   assetGuid;
    CADacomb::GUID                                   componentGuid;
    std::vector<CADacomb::GUID>                      resultAssetGuids;
    glm::dmat4                                       assetTransformation{ 1.0 };
    std::vector<std::shared_ptr<TriangulationAsset>> createdAssets;
};
