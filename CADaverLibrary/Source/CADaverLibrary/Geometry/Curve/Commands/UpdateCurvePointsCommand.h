#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <glm/glm.hpp>
#include <vector>

class CurveAsset;

// Mergeable command that updates the control points and flags of a CurveAsset with single-step drag undo.
class UpdateCurvePointsCommand : public Command
{
  public:
    UpdateCurvePointsCommand();
    virtual ~UpdateCurvePointsCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

    virtual bool isMergeable() const override;
    virtual bool merge(const Command& other) override;

  private:
    void syncCurvePorts(Database& database, const CurveAsset& curveAsset) const;

    CADacomb::GUID          assetGuid;
    std::vector<glm::dvec3> newPoints;
    std::vector<glm::dvec3> previousPoints;
    bool                    newClosed       = false;
    bool                    previousClosed  = false;
    bool                    newInterpolate  = true;
    bool                    prevInterpolate = true;
    bool                    hasFlags        = false;
};
