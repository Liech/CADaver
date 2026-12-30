#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"
#include "Region/Rect/AABB2.h"

#include <memory>
#include <string>

class RectRegionAsset;

// Creates a new RectRegionAsset in the project with local 2D min/max bounds.
class CreateRectRegionCommand final : public Command
{
  public:
    CreateRectRegionCommand();
    virtual ~CreateRectRegionCommand();

    std::string getType() const override;
    int         getVersion() const override;
    std::string getDescription() const override;

    void setInput(const Polyglot::Node& input) override;
    void execute(Database& database) override;

    bool   isUndoable() const override;
    void   undo(Database& database) override;
    void   redo(Database& database) override;
    size_t getUndoSize() const override;

  private:
    CADacomb::GUID                   assetGuid;
    std::string                      name;
    AABB2                            bounds;
    std::shared_ptr<RectRegionAsset> createdAsset;
};
