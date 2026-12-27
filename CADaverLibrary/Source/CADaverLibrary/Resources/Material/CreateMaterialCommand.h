#pragma once

#include "Core/Execution/Command.h"

#include <cstdint>
#include <glm/glm.hpp>
#include <memory>
#include <string>

class MaterialResource;

// Command to create a new MaterialResource in the project.
class CreateMaterialCommand : public Command
{
  public:
    CreateMaterialCommand();
    virtual ~CreateMaterialCommand();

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
    CADacomb::GUID                    assetGuid;
    std::string                       name;
    glm::vec3                         color = glm::vec3(0.75f, 0.78f, 0.82f);
    uint8_t                           index = 1u;
    std::shared_ptr<MaterialResource> createdAsset;
};
