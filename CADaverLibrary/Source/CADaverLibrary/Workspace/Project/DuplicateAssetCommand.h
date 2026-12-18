#pragma once

#include "CADacomb/Scene/Asset/UndoSnapshot.h"
#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <vector>

namespace CADacomb::SceneGraph
{
    class SceneGraph;
}

// Command to duplicate an asset and its attached subtree as a free node subtree in the SceneGraph.
class DuplicateAssetCommand : public Command
{
  public:
    DuplicateAssetCommand();
    virtual ~DuplicateAssetCommand();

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

    CADacomb::GUID                asset;
    std::vector<CADacomb::GUID>   createdAssets;
    CADacomb::Scene::UndoSnapshot redoSnapshot;
};
