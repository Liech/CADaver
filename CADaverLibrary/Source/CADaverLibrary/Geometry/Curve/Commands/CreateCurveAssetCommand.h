#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"
#include "Geometry/Curve/CurveKind.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

class CurveAsset;

// Command that creates a new CurveAsset in the project with full undo/redo support.
class CreateCurveAssetCommand : public Command
{
  public:
    CreateCurveAssetCommand();
    virtual ~CreateCurveAssetCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    CADacomb::GUID              assetGuid;
    std::string                 name      = "Curve";
    CurveKind                   curveKind = CurveKind::Spline;
    std::vector<glm::dvec3>     controlPoints;
    bool                        closed      = false;
    bool                        interpolate = true;
    CADacomb::GUID              createdGuid;
    std::shared_ptr<CurveAsset> createdAsset;
};
