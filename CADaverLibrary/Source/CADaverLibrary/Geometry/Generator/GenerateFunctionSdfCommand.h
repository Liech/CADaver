#pragma once

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Math/Formula/Formula.h"
#include "Core/Execution/Command.h"

#include <memory>
#include <string>

class Asset;

// Command to generate a BoxRegionAsset with a linked SdfResource from a Slang-dialect Formula.
class GenerateFunctionSdfCommand final : public Command
{
  public:
    GenerateFunctionSdfCommand();
    virtual ~GenerateFunctionSdfCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;

    virtual void setInput(const Polyglot::Node& node) override;
    virtual void execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    std::shared_ptr<Asset> createdRegion;
    std::shared_ptr<Asset> createdResource;
    CADacomb::GUID         assetGuid;
    CADacomb::Formula      formula;
    CADacomb::AABB3        bounds{ glm::dvec3(-1.0), glm::dvec3(1.0) };
    std::string            assetName = "FunctionSDF";
};
