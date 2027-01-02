#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace CADacomb::CAD
{
    class Shape;
}

// Command that splits a B-Rep edge of a CadAsset at a normalized parameter, creating a new vertex.
class SplitCadEdgeCommand final : public Command
{
  public:
    SplitCadEdgeCommand();
    virtual ~SplitCadEdgeCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual std::vector<AssetAccessRequest> getRequiredAssets(const Database& database) const override;

    virtual void setInput(const Polyglot::Node& node) override;
    virtual void execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    CADacomb::GUID                        assetGuid;
    long                                  edgeId    = 0;
    double                                parameter = 0.5;
    std::shared_ptr<CADacomb::CAD::Shape> previousShape;
    std::shared_ptr<CADacomb::CAD::Shape> splitShape;
};
