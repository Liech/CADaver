#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"
#include "Region/Rect/AABB2.h"

#include <string>

// Updates the local 2D min/max bounds of an existing RectRegionAsset with undo/redo and drag merging.
class UpdateRectRegionCommand final : public Command
{
  public:
    UpdateRectRegionCommand();
    virtual ~UpdateRectRegionCommand();

    std::string getType() const override;
    int         getVersion() const override;
    std::string getDescription() const override;

    void setInput(const Polyglot::Node& input) override;
    void execute(Database& database) override;

    bool   isUndoable() const override;
    void   undo(Database& database) override;
    void   redo(Database& database) override;
    size_t getUndoSize() const override;

    bool isMergeable() const override;
    bool merge(const Command& other) override;

  private:
    CADacomb::GUID assetGuid;
    AABB2          newBounds;
    AABB2          previousBounds;
    bool           executed = false;
};
