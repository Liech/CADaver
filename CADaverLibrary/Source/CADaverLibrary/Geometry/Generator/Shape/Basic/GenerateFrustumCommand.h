#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <memory>

#include <cstddef>
#include <string>

class TriangulationAsset;

// Generates a parametric frustum triangulation asset.
class GenerateFrustumCommand : public Command
{
  public:
    GenerateFrustumCommand();
    virtual ~GenerateFrustumCommand();

    virtual std::string    getType() const override;
    virtual int            getVersion() const override;
    virtual std::string    getDescription() const override;
    virtual bool           isReadOnly() const override;
    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    CADacomb::GUID                      assetGuid;
    std::string                         assetName;
    std::shared_ptr<TriangulationAsset> createdAsset;
    size_t                              segments     = 32;
    float                               bottomRadius = 1.0f;
    float                               topRadius    = 0.5f;
    float                               height       = 1.0f;
};
