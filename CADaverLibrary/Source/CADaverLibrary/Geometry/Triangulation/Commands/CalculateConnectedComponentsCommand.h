#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"
#include "Workspace/Selection/Selection.h"

#include <memory>
#include <string>

class FaceValuesResource;

// Calculates connected components on a TriangulationAsset and links a FaceValuesResource.
class CalculateConnectedComponentsCommand : public Command
{
  public:
    CalculateConnectedComponentsCommand();
    virtual ~CalculateConnectedComponentsCommand();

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
    std::string                         name;
    std::shared_ptr<FaceValuesResource> addedResource;
    Selection                           previousSelection;
};
