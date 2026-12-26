#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <cstdint>
#include <glm/glm.hpp>
#include <string>

// Command to update the color and table index of an existing MaterialResource.
class UpdateMaterialCommand : public Command
{
  public:
    UpdateMaterialCommand();
    virtual ~UpdateMaterialCommand();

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
    CADacomb::GUID assetGuid;
    glm::vec3      previousColor = glm::vec3(0.75f, 0.78f, 0.82f);
    glm::vec3      newColor      = glm::vec3(0.75f, 0.78f, 0.82f);
    uint8_t        previousIndex = 1u;
    uint8_t        newIndex      = 1u;
    bool           executed      = false;
};
