#pragma once

#include "CADacomb/Scene/Asset/UndoSnapshot.h"
#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <vector>

class Asset;

namespace CADacomb::SceneGraph
{
    class SceneGraph;
}

// Command to remove an asset and its attached subtree from the project.
class RemoveAssetCommand : public Command
{
  public:
    RemoveAssetCommand();
    virtual ~RemoveAssetCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    static std::vector<CADacomb::GUID> collectSubtree(const CADacomb::SceneGraph::SceneGraph& graph, const CADacomb::GUID& rootId);

    CADacomb::GUID                      assetGuid;
    std::vector<CADacomb::GUID>         removedAssetIds;
    std::vector<std::shared_ptr<Asset>> removedAssets;
    CADacomb::Scene::UndoSnapshot       undoSnapshot;
    size_t                              undoByteSize = 0;
};
