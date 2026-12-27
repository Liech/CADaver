#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Geometry/Volume/SVO/Generator/LandscapeConfig.h"
#include "Core/Execution/Command.h"

#include <cstdint>
#include <memory>
#include <string>

class Asset;

// Command to generate a volumetric landscape SVO asset.
class GenerateLandscapeCommand : public Command
{
  public:
    GenerateLandscapeCommand();
    virtual ~GenerateLandscapeCommand();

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
    CADacomb::GUID            assetGuid;
    CADacomb::LandscapeConfig config;
    std::shared_ptr<Asset>    createdAsset;
    uint32_t                  dimension = 64;
    std::string               assetName = "Landscape";
};
