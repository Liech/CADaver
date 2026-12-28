#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <utility>
#include <vector>

namespace CADacomb::SceneGraph
{
    class SceneGraph;
}

// Command to set the visibility state of an asset and optionally its attached subtree.
class SetAssetVisibilityCommand : public Command
{
  public:
    SetAssetVisibilityCommand();
    virtual ~SetAssetVisibilityCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual std::vector<AssetAccessRequest> getRequiredAssets(const Database& database) const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    static std::vector<CADacomb::GUID> collectSubtree(const CADacomb::SceneGraph::SceneGraph& graph, const CADacomb::GUID& rootId);

    CADacomb::GUID                               assetGuid;
    bool                                         visible   = true;
    bool                                         recursive = false;
    std::vector<std::pair<CADacomb::GUID, bool>> previousVisibilities;
};
