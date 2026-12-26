#pragma once

#include "Core/Execution/Command.h"

#include <glm/glm.hpp>
#include <memory>
#include <vector>

class Asset;

// Command to clear all assets from the project.
class ClearProjectCommand : public Command
{
  public:
    ClearProjectCommand();
    virtual ~ClearProjectCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

  private:
    std::vector<std::shared_ptr<Asset>> clearedAssets;
    std::vector<glm::dmat4>             clearedTransformations;
};
