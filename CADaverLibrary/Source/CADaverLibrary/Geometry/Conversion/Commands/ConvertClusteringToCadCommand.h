#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

class CadAsset;

// Converts a TriangulationAsset's FaceValuesComponent clustering into a CadAsset.
class ConvertClusteringToCadCommand : public Command
{
  public:
    ConvertClusteringToCadCommand();
    virtual ~ConvertClusteringToCadCommand();

    std::string getType() const override;
    int         getVersion() const override;
    std::string getDescription() const override;
    bool        isReadOnly() const override;

    std::vector<AssetAccessRequest> getRequiredAssets(const Database& database) const override;

    void           setInput(const Polyglot::Node& node) override;
    Polyglot::Node execute(Database& database) override;

    bool   isUndoable() const override;
    void   undo(Database& database) override;
    void   redo(Database& database) override;
    size_t getUndoSize() const override;

  private:
    CADacomb::GUID            assetGuid;
    CADacomb::GUID            resultAssetGuid;
    CADacomb::GUID            componentGuid;
    double                    planarityTolerance        = 1e-3;
    double                    boundarySimplifyTolerance = 1e-4;
    double                    stitchTolerance           = 1e-3;
    bool                      tryMakeSolid              = true;
    std::shared_ptr<CadAsset> createdAsset;
    glm::dmat4                assetTransformation{ 1.0 };
};
