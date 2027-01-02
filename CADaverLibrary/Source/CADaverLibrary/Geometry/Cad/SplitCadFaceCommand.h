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

// Command that connects two B-Rep vertices on a shared face to split the face into two sub-faces.
class SplitCadFaceCommand final : public Command
{
  public:
    SplitCadFaceCommand();
    virtual ~SplitCadFaceCommand();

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
    long                                  faceId    = 0;
    long                                  vertexIdA = 0;
    long                                  vertexIdB = 0;
    std::shared_ptr<CADacomb::CAD::Shape> previousShape;
    std::shared_ptr<CADacomb::CAD::Shape> splitShape;
};
