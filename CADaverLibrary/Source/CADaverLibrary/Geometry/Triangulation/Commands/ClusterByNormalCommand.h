#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"
#include "Workspace/Selection/SelectionEntry.h"

#include <memory>
#include <string>
#include <vector>

class FaceValuesResource;

// Clusters triangulation faces by normal angle threshold and links a FaceValuesResource.
class ClusterByNormalCommand : public Command
{
  public:
    ClusterByNormalCommand();
    virtual ~ClusterByNormalCommand();

    std::string getType() const override;
    int         getVersion() const override;
    std::string getDescription() const override;
    bool        isReadOnly() const override;

    std::vector<CADacomb::GUID> getRequiredAssets(const Database& database) const override;

    void           setInput(const Polyglot::Node& node) override;
    Polyglot::Node execute(Database& database) override;

    bool   isUndoable() const override;
    void   undo(Database& database) override;
    void   redo(Database& database) override;
    size_t getUndoSize() const override;

  private:
    CADacomb::GUID                      assetGuid;
    CADacomb::GUID                      resultAssetGuid;
    bool                                neighborThresholdActive = true;
    double                              neighborThreshold       = 35.0;
    bool                                overallThresholdActive  = false;
    double                              overallThreshold        = 45.0;
    bool                                withoutHoles            = false;
    std::string                         componentName           = "Normal Clusters";
    std::shared_ptr<FaceValuesResource> addedResource;
    CADacomb::GUID                      addedResourceGuid;
    std::vector<SelectionEntry>         previousSelection;
};
