#pragma once

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <cstddef>
#include <memory>
#include <string>

class Asset;

// Command to generate a BoxRegionAsset with a linked CurveSdfResource.
class GenerateCurveSdfCommand final : public Command
{
  public:
    GenerateCurveSdfCommand();
    virtual ~GenerateCurveSdfCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void setInput(const Polyglot::Node& input) override;
    virtual void execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    std::shared_ptr<Asset> createdRegion;
    std::shared_ptr<Asset> createdResource;
    CADacomb::GUID         assetGuid;
    CADacomb::AABB3        bounds{ glm::dvec3(-2.0), glm::dvec3(2.0) };
    std::string            name;
    std::string            expression;
    std::string            helper;
    size_t                 samplesPerCurve = 8;
    double                 smoothBlend     = 0.0;
    double                 padding         = 0.5;
};
